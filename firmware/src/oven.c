#include "oven.h"
#include "config.h"

/* ---------- Small text helpers (no printf, to keep the PIC build small) ---------- */

static void line_clear(char *l)
{
    uint8_t i;
    for (i = 0; i < 16; i++) l[i] = ' ';
    l[16] = '\0';
}

/* Copy s into the line starting at column col, clipped to 16 characters. */
static void put_str(char *l, uint8_t col, const char *s)
{
    while (*s && col < 16) l[col++] = *s++;
}

/* Right-aligned unsigned number in `width` columns. */
static void put_num(char *l, uint8_t col, uint16_t v, uint8_t width)
{
    uint8_t i;
    for (i = width; i > 0; i--) {
        if (col + i - 1 < 16) {
            if (v > 0 || i == width) l[col + i - 1] = (char)('0' + (v % 10));
            else l[col + i - 1] = ' ';
        }
        v /= 10;
    }
}

/* Two-digit number with leading zero, for mm:ss. */
static void put_2d(char *l, uint8_t col, uint16_t v)
{
    if (col + 1 < 16) {
        l[col]     = (char)('0' + ((v / 10) % 10));
        l[col + 1] = (char)('0' + (v % 10));
    }
}

static void put_mmss(char *l, uint8_t col, uint16_t seconds)
{
    put_2d(l, col, seconds / 60);
    l[col + 2] = ':';
    put_2d(l, col + 3, seconds % 60);
}

/* Tenths of a degree as "24.4" (4 characters, no sign; negatives show as 0.0). */
static void put_tenths(char *l, uint8_t col, int16_t dc)
{
    uint16_t v = (dc < 0) ? 0 : (uint16_t)dc;
    uint16_t whole = v / 10;
    put_num(l, col, whole, 3);
    l[col + 3] = '.';
    l[col + 4] = (char)('0' + (v % 10));
}

/* ---------- Keypad number entry ---------- */

static void entry_clear(oven_t *o)
{
    o->entry = 0;
    o->entry_len = 0;
}

static void entry_digit(oven_t *o, char key, uint8_t max_len)
{
    if (key >= '0' && key <= '9' && o->entry_len < max_len) {
        o->entry = (uint16_t)(o->entry * 10 + (uint16_t)(key - '0'));
        o->entry_len++;
    }
}

static void entry_backspace(oven_t *o)
{
    if (o->entry_len > 0) {
        o->entry /= 10;
        o->entry_len--;
    }
}

/* ---------- State handling ---------- */

void oven_init(oven_t *o)
{
    o->state = ST_MENU;
    entry_clear(o);
    o->set_time_s = 0;
    o->set_temp_c = 0;
    o->remaining_s = 0;
    o->sec_ticks = 0;
    o->heater_on = false;
    o->started = false;
    o->hold_ticks = 0;
    o->msg_ticks = 0;
}

static void go_menu(oven_t *o)
{
    o->state = ST_MENU;
    o->heater_on = false;
    entry_clear(o);
}

static void start_cook(oven_t *o)
{
    o->state = ST_COOK;
    o->remaining_s = o->set_time_s;
    o->sec_ticks = 0;
    o->heater_on = false;
    o->started = (PREHEAT_FIRST == 0);
    o->hold_ticks = 0;
}

static void draw_menu(oven_outputs_t *out)
{
    put_str(out->line1, 0, "1:Cook (time+C)");
    put_str(out->line2, 0, "2:Temp / Weight");
}

static void draw_monitor(const oven_inputs_t *in, oven_outputs_t *out)
{
    uint16_t kg10 = in->weight_g / 100;           /* tenths of a kg */
    put_str(out->line1, 0, "Temp:");
    put_tenths(out->line1, 5, in->temp_dc);
    out->line1[10] = 'C';
    put_str(out->line2, 0, "Weight:");
    put_num(out->line2, 7, kg10 / 10, 2);
    out->line2[9] = '.';
    out->line2[10] = (char)('0' + (kg10 % 10));
    put_str(out->line2, 11, "kg");
}

static void step_set_time(oven_t *o, const oven_inputs_t *in, oven_outputs_t *out)
{
    uint16_t mm, ss, total;
    char k = in->key;

    if (k >= '0' && k <= '9') {
        entry_digit(o, k, 4);
    } else if (k == '*') {
        if (o->entry_len == 0) { go_menu(o); return; }
        entry_backspace(o);
    } else if (k == '#') {
        total = (uint16_t)((o->entry / 100) * 60 + (o->entry % 100));
        if (total >= 1 && total <= TIME_MAX_SEC) {
            o->set_time_s = total;
            entry_clear(o);
            o->state = ST_SET_TEMP;
            return;
        }
        o->msg_ticks = MSG_TICKS;
    }

    mm = o->entry / 100;
    ss = o->entry % 100;
    put_str(out->line1, 0, "Set time  ");
    put_2d(out->line1, 10, mm);
    out->line1[12] = ':';
    put_2d(out->line1, 13, ss);
    if (o->msg_ticks > 0) {
        o->msg_ticks--;
        put_str(out->line2, 0, "Max 99:59, > 0");
    } else {
        put_str(out->line2, 0, "#:next *:back");
    }
}

static void step_set_temp(oven_t *o, const oven_inputs_t *in, oven_outputs_t *out)
{
    char k = in->key;

    if (k >= '0' && k <= '9') {
        entry_digit(o, k, 3);
    } else if (k == '*') {
        if (o->entry_len == 0) {
            o->state = ST_SET_TIME;
            return;
        }
        entry_backspace(o);
    } else if (k == '#') {
        if (o->entry >= TEMP_SET_MIN_C && o->entry <= TEMP_SET_MAX_C) {
            o->set_temp_c = o->entry;
            start_cook(o);
            return;
        }
        o->msg_ticks = MSG_TICKS;
    }

    put_str(out->line1, 0, "Set temp");
    put_num(out->line1, 11, o->entry, 3);
    out->line1[15] = 'C';
    if (o->msg_ticks > 0) {
        o->msg_ticks--;
        put_str(out->line2, 0, "Range ");
        put_num(out->line2, 6, TEMP_SET_MIN_C, 2);
        out->line2[8] = '-';
        put_num(out->line2, 9, TEMP_SET_MAX_C, 3);
        out->line2[12] = 'C';
    } else {
        put_str(out->line2, 0, "#:start *:back");
    }
}

static void step_cook(oven_t *o, const oven_inputs_t *in, oven_outputs_t *out)
{
    int16_t set_dc = (int16_t)(o->set_temp_c * 10);

    if (in->key == '*') {                      /* cancel: always safe, heater off */
        go_menu(o);
        return;
    }

    if (in->temp_dc >= TEMP_TRIP_DC) {         /* over-temperature trip */
        o->state = ST_FAULT;
        o->heater_on = false;
        o->hold_ticks = FAULT_BEEP_TICKS;      /* beep on the first fault tick */
        return;
    }

    if (in->door_open) {
        o->heater_on = false;                  /* door open: heater off, timer paused */
        o->hold_ticks++;
        if (o->hold_ticks >= DOOR_BEEP_TICKS) {
            o->hold_ticks = 0;
            out->beeps = 1;
        }
    } else {
        o->hold_ticks = 0;
        if (in->temp_dc <= set_dc - HYST_DC) o->heater_on = true;
        else if (in->temp_dc >= set_dc) o->heater_on = false;

        if (!o->started && in->temp_dc >= set_dc) o->started = true;

        if (o->started) {
            o->sec_ticks++;
            if (o->sec_ticks >= TICKS_PER_SEC) {
                o->sec_ticks = 0;
                if (o->remaining_s > 0) o->remaining_s--;
                if (o->remaining_s == 0) {     /* finished */
                    o->state = ST_DONE;
                    o->heater_on = false;
                    o->hold_ticks = 0;
                    out->beeps = 5;
                    return;
                }
            }
        }
    }

    out->heater = o->heater_on;
    out->heat_indicator = o->heater_on;

    put_num(out->line1, 0, (uint16_t)(in->temp_dc < 0 ? 0 : (in->temp_dc + 5) / 10), 3);
    out->line1[3] = '>';
    put_num(out->line1, 4, o->set_temp_c, 3);
    out->line1[7] = 'C';
    put_mmss(out->line1, 11, o->remaining_s);

    if (in->door_open)         put_str(out->line2, 0, "Door open!");
    else if (!o->started)      put_str(out->line2, 0, "Pre-heating");
    else if (o->heater_on)     put_str(out->line2, 0, "Heater ON");
    else                       put_str(out->line2, 0, "Heater off");
}

static void step_done(oven_t *o, const oven_inputs_t *in, oven_outputs_t *out)
{
    o->hold_ticks++;
    if (in->key != 0 || o->hold_ticks >= DONE_SHOW_TICKS) {
        go_menu(o);
        return;
    }
    put_str(out->line1, 0, "Cooked!");
    put_str(out->line2, 0, "Enjoy your meal");
}

static void step_fault(oven_t *o, const oven_inputs_t *in, oven_outputs_t *out)
{
    o->heater_on = false;                      /* heater stays off in a fault */
    o->hold_ticks++;
    if (o->hold_ticks >= FAULT_BEEP_TICKS) {
        o->hold_ticks = 0;
        out->beeps = 3;
    }
    if (in->key == '*' && in->temp_dc < TEMP_RESET_DC) {
        go_menu(o);
        return;
    }
    put_str(out->line1, 0, "OVER TEMPERATURE");
    put_str(out->line2, 0, "Cool, press *   ");
}

/* Run the current state once. It may change o->state. */
static void run_state(oven_t *o, const oven_inputs_t *in, oven_outputs_t *out)
{
    switch (o->state) {
    case ST_MENU:
        if (in->key == '1') { entry_clear(o); o->state = ST_SET_TIME; }
        else if (in->key == '2') { o->state = ST_MONITOR; }
        else draw_menu(out);
        break;

    case ST_MONITOR:
        if (in->key == '*') go_menu(o);
        else draw_monitor(in, out);
        break;

    case ST_SET_TIME:
        step_set_time(o, in, out);
        break;

    case ST_SET_TEMP:
        step_set_temp(o, in, out);
        break;

    case ST_COOK:
        step_cook(o, in, out);
        break;

    case ST_DONE:
        step_done(o, in, out);
        break;

    case ST_FAULT:
        step_fault(o, in, out);
        break;
    }
}

void oven_step(oven_t *o, const oven_inputs_t *in, oven_outputs_t *out)
{
    oven_state_t before = o->state;
    oven_inputs_t nokey;

    out->heater = false;
    out->heat_indicator = false;
    out->beeps = 0;
    line_clear(out->line1);
    line_clear(out->line2);

    run_state(o, in, out);

    if (o->state != before) {
        /* The state changed on this tick: draw the new state once, with no key pressed. */
        nokey = *in;
        nokey.key = 0;
        line_clear(out->line1);
        line_clear(out->line2);
        run_state(o, &nokey, out);
    }
}
