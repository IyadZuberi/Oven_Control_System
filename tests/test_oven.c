/*
 * Host tests for the oven logic (oven.c, convert.c). No PIC or compiler vendor needed.
 *
 *   gcc -std=c99 -Wall -Wextra -I firmware/src tests/test_oven.c firmware/src/oven.c firmware/src/convert.c -o test_oven
 *   ./test_oven
 */
#include <stdio.h>
#include <string.h>
#include "oven.h"
#include "convert.h"
#include "config.h"

static int checks = 0, failures = 0;

#define CHECK(cond) do { checks++; if (!(cond)) { failures++; \
    printf("FAIL line %d: %s\n", __LINE__, #cond); } } while (0)

static oven_t oven;
static oven_inputs_t in;
static oven_outputs_t out;
static uint16_t beeps_total;

static void reset(void)
{
    oven_init(&oven);
    memset(&in, 0, sizeof(in));
    in.temp_dc = 250;               /* 25.0 C room temperature */
    memset(&out, 0, sizeof(out));
    beeps_total = 0;
}

static void tick(void)
{
    oven_step(&oven, &in, &out);
    beeps_total = (uint16_t)(beeps_total + out.beeps);
    in.key = 0;                     /* a key is a single-tick event */
}

static void press(char k)
{
    in.key = k;
    tick();
}

static void type(const char *keys)
{
    while (*keys) press(*keys++);
}

static void ticks(unsigned n)
{
    while (n--) tick();
}

static void seconds(unsigned n)
{
    ticks(n * TICKS_PER_SEC);
}

static void start_cook(const char *time_digits, const char *temp_digits)
{
    press('1');
    type(time_digits);
    press('#');
    type(temp_digits);
    press('#');
}

/* ---------- Conversions ---------- */
static void test_convert(void)
{
    CHECK(adc_to_mv(0) == 0);
    CHECK(adc_to_mv(1023) == 5000);
    CHECK(adc_to_mv(2000) == 5000);                 /* clamped */
    CHECK(adc_to_temp_dc(0) == 0);
    CHECK(adc_to_temp_dc(1023) == 5000);            /* 500.0 C at full scale */
    CHECK(adc_to_temp_dc(51) == 249);               /* 249 mV = 24.9 C */
    CHECK(door_open_from_mv(500) == false);           /* bench: about 0.5 V door closed */
    CHECK(door_open_from_mv(1400) == true);           /* bench: about 1.4 V door open */
    CHECK(adc_to_weight_g(0) == 0);
    CHECK(adc_to_weight_g(196) >= 995 && adc_to_weight_g(196) <= 1010);   /* about 0.96 V x 1.047 = 1.0 kg */
}

/* ---------- Menus and keypad entry ---------- */
static void test_menu(void)
{
    reset();
    tick();
    CHECK(oven.state == ST_MENU);
    CHECK(strncmp(out.line1, "1:Cook", 6) == 0);
    CHECK(strncmp(out.line2, "2:Temp", 6) == 0);
    CHECK(!out.heater);

    press('2');
    CHECK(oven.state == ST_MONITOR);
    in.temp_dc = 245;
    in.weight_g = 1500;
    tick();
    CHECK(strncmp(out.line1, "Temp: 24.5C", 11) == 0);
    CHECK(strncmp(out.line2, "Weight: 1.5kg", 13) == 0);
    press('*');
    CHECK(oven.state == ST_MENU);
}

static void test_time_entry(void)
{
    reset();
    press('1');
    CHECK(oven.state == ST_SET_TIME);
    CHECK(strncmp(out.line1, "Set time  00:00", 15) == 0);
    type("130");
    tick();
    CHECK(strncmp(out.line1, "Set time  01:30", 15) == 0);   /* digits shift in from the right */
    press('*');                                              /* backspace */
    tick();
    CHECK(strncmp(out.line1, "Set time  00:13", 15) == 0);
    press('*'); press('*');
    CHECK(oven.state == ST_SET_TIME);
    press('#');                                              /* 00:00 is not allowed */
    CHECK(oven.state == ST_SET_TIME);
    CHECK(strncmp(out.line2, "Max 99:59", 9) == 0);
    press('*');                                              /* empty: back to the menu */
    CHECK(oven.state == ST_MENU);
}

static void test_temp_entry(void)
{
    reset();
    press('1'); type("0100"); press('#');
    CHECK(oven.state == ST_SET_TEMP);
    type("150");
    press('#');                                              /* above the 100 C limit */
    CHECK(oven.state == ST_SET_TEMP);
    CHECK(strncmp(out.line2, "Range", 5) == 0);
    press('*'); press('*'); press('*');
    type("10");
    press('#');                                              /* below the minimum */
    CHECK(oven.state == ST_SET_TEMP);
    press('*'); press('*');
    type("80");
    press('#');
    CHECK(oven.state == ST_COOK);
    CHECK(oven.set_time_s == 60);
    CHECK(oven.set_temp_c == 80);
    CHECK(oven.remaining_s == 60);
}

static void test_back_from_temp(void)
{
    reset();
    press('1'); type("0030"); press('#');
    CHECK(oven.state == ST_SET_TEMP);
    press('*');
    CHECK(oven.state == ST_SET_TIME);
}

/* ---------- Cooking ---------- */
static void test_thermostat(void)
{
    reset();
    start_cook("0020", "80");                                /* 20 s at 80 C */
    in.temp_dc = 250;
    tick();
    CHECK(out.heater);                                       /* cold: heater on */
    CHECK(out.heat_indicator);
    in.temp_dc = 790;
    tick();
    CHECK(out.heater);                                       /* inside the band: stays on */
    in.temp_dc = 800;
    tick();
    CHECK(!out.heater);                                      /* at the set-point: off */
    in.temp_dc = 790;
    tick();
    CHECK(!out.heater);                                      /* band: stays off */
    in.temp_dc = 770;
    tick();
    CHECK(out.heater);                                       /* 3.0 C below: on again */
    CHECK(strncmp(out.line1, " 77>", 4) == 0 || strncmp(out.line1, " 77", 3) == 0);
}

static void test_timer_and_done(void)
{
    reset();
    start_cook("0005", "60");                                /* 5 s */
    in.temp_dc = 600;
    seconds(2);
    CHECK(oven.state == ST_COOK);
    CHECK(oven.remaining_s == 3);
    seconds(3);
    CHECK(oven.state == ST_DONE);
    CHECK(!out.heater);
    CHECK(beeps_total == 5);
    CHECK(strncmp(out.line1, "Cooked!", 7) == 0);
    ticks(DONE_SHOW_TICKS);
    CHECK(oven.state == ST_MENU);
}

static void test_door(void)
{
    reset();
    start_cook("0010", "80");
    in.temp_dc = 250;
    tick();
    CHECK(out.heater);
    in.door_open = true;
    tick();
    CHECK(!out.heater);                                      /* door open: heater off */
    CHECK(strncmp(out.line2, "Door open!", 10) == 0);
    uint16_t before = oven.remaining_s;
    beeps_total = 0;
    seconds(4);
    CHECK(oven.remaining_s == before);                       /* timer paused */
    CHECK(beeps_total >= 1);                                 /* reminder beeps */
    CHECK(!out.heater);
    in.door_open = false;
    tick();
    CHECK(out.heater);                                       /* resumes heating */
    seconds(2);
    CHECK(oven.remaining_s < before);                        /* and counting */
}

static void test_cancel(void)
{
    reset();
    start_cook("0100", "80");
    in.temp_dc = 250;
    tick();
    CHECK(out.heater);
    press('*');
    CHECK(oven.state == ST_MENU);
    CHECK(!out.heater);
}

static void test_overtemp(void)
{
    reset();
    start_cook("0100", "100");
    in.temp_dc = 1100;                                       /* 110.0 C trips */
    tick();
    CHECK(oven.state == ST_FAULT);
    CHECK(!out.heater);
    CHECK(strncmp(out.line1, "OVER TEMP", 9) == 0);
    CHECK(beeps_total >= 3);
    seconds(10);
    CHECK(oven.state == ST_FAULT);
    CHECK(!out.heater);
    press('*');                                              /* still too hot: no reset */
    CHECK(oven.state == ST_FAULT);
    in.temp_dc = 900;
    press('*');
    CHECK(oven.state == ST_MENU);
}

static void test_preheat_option(void)
{
    /* With PREHEAT_FIRST = 0 (default) the timer runs from the start. */
    reset();
    start_cook("0010", "60");
    in.temp_dc = 250;
    seconds(2);
#if PREHEAT_FIRST
    CHECK(oven.remaining_s == 10);
#else
    CHECK(oven.remaining_s == 8);
#endif
}

/* ---------- Thermal simulation: closed loop over a whole cook ---------- */
static void test_simulation(void)
{
    int16_t temp_dc = 200;                                   /* 20.0 C */
    int heater_ticks = 0, tick_count = 0;
    int16_t max_dc = 0, min_after_reach = 9999;
    int reached = 0;

    reset();
    start_cook("0300", "70");                                /* 3 min at 70 C */
    while (oven.state == ST_COOK && tick_count < 20 * 600) {
        in.temp_dc = temp_dc;
        tick();
        if (out.heater) { heater_ticks++; temp_dc = (int16_t)(temp_dc + 3); }   /* +0.3 C per tick = 6 C/s */
        if (temp_dc > 200 && !out.heater && (tick_count % 5 == 0)) temp_dc--;   /* slow cool-down */
        if (temp_dc > max_dc) max_dc = temp_dc;
        if (temp_dc >= 700) reached = 1;
        if (reached && temp_dc < min_after_reach) min_after_reach = temp_dc;
        tick_count++;
    }
    CHECK(oven.state == ST_DONE || oven.state == ST_MENU);
    CHECK(tick_count / TICKS_PER_SEC >= 179 && tick_count / TICKS_PER_SEC <= 181);  /* 180 s */
    CHECK(max_dc < 700 + 20);                                /* overshoot under 2 C */
    CHECK(min_after_reach > 700 - HYST_DC - 20);             /* stays near the set-point */
    CHECK(heater_ticks > 0 && heater_ticks < tick_count);
}

int main(void)
{
    test_convert();
    test_menu();
    test_time_entry();
    test_temp_entry();
    test_back_from_temp();
    test_thermostat();
    test_timer_and_done();
    test_door();
    test_cancel();
    test_overtemp();
    test_preheat_option();
    test_simulation();

    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
