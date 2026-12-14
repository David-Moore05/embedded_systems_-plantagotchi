/*
 * test_protocol.c – Unit tests for protocol.c (H1–H5).
 *
 * Checks each message against the examples in docs/03-initial-plan.md, that
 * a full buffer is reported, that host text is escaped, and that commands
 * are parsed or refused correctly. Runs on the computer, not the board:
 * see run.sh.
 */
#include <string.h>
#include "unity.h"
#include "protocol.h"

#define BUF_LEN   512
#define SMALL_LEN 8

static char buf[BUF_LEN];

void setUp(void) { memset(buf, 0, sizeof buf); }
void tearDown(void) {}

/* ---- Task names ---- */

static void test_task_names(void)
{
    TEST_ASSERT_EQUAL_STRING("ctrl", proto_task_name(TASK_CTRL));
    TEST_ASSERT_EQUAL_STRING("mqtt_pub", proto_task_name(TASK_MQTT_PUB));
    TEST_ASSERT_EQUAL_STRING("stats", proto_task_name(TASK_STATS));
    TEST_ASSERT_EQUAL_STRING("?", proto_task_name(TASK_COUNT));
}

/* ---- Messages ---- */

static void test_telemetry_matches_the_plan(void)
{
    telemetry_t t = {
        .plant = { .reading = { 52, 70, 21.4f }, .mood = MOOD_HAPPY, .reason = REASON_NONE,
                   .pump = PUMP_IDLE },
        .misses = 0,
    };
    int n = proto_telemetry(buf, sizeof buf, 128, 128034, &t);
    const char *expected = "{\"v\":1,\"seq\":128,\"t_ms\":128034,\"m\":52,\"l\":70,\"t\":21.4,"
                           "\"mood\":\"happy\",\"reason\":\"\",\"pump\":\"idle\",\"misses\":0}";
    TEST_ASSERT_EQUAL_STRING(expected, buf);
    TEST_ASSERT_EQUAL_INT(strlen(expected), n);
}

static void test_telemetry_sad_reason(void)
{
    telemetry_t t = {
        .plant = { .reading = { 18, 60, 22.0f }, .mood = MOOD_SAD, .reason = REASON_THIRSTY,
                   .pump = PUMP_WATERING },
        .misses = 2,
    };
    proto_telemetry(buf, sizeof buf, 1, 5, &t);
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"mood\":\"sad\",\"reason\":\"thirsty\",\"pump\":\"watering\""));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"misses\":2}"));
}

static void test_pump_event_matches_the_plan(void)
{
    event_t e = { .type = EVENT_PUMP, .pump = { PUMP_IDLE, PUMP_WATERING, 29 } };
    proto_event(buf, sizeof buf, 7, 130100, &e);
    TEST_ASSERT_EQUAL_STRING("{\"v\":1,\"seq\":7,\"t_ms\":130100,\"type\":\"pump\","
                             "\"from\":\"idle\",\"to\":\"watering\",\"m\":29}", buf);
}

static void test_mood_event(void)
{
    event_t e = { .type = EVENT_MOOD, .mood = { MOOD_OKAY, MOOD_SAD, REASON_HOT } };
    proto_event(buf, sizeof buf, 3, 10, &e);
    TEST_ASSERT_EQUAL_STRING("{\"v\":1,\"seq\":3,\"t_ms\":10,\"type\":\"mood\","
                             "\"from\":\"okay\",\"to\":\"sad\",\"reason\":\"hot\"}", buf);
}

static void test_boot_event(void)
{
    event_t e = { .type = EVENT_BOOT, .boot = { 1 } };
    proto_event(buf, sizeof buf, 0, 0, &e);
    TEST_ASSERT_EQUAL_STRING("{\"v\":1,\"seq\":0,\"t_ms\":0,\"type\":\"boot\","
                             "\"reset\":1,\"fw\":\"" FW_VERSION "\"}", buf);
}

static void test_stats_matches_the_plan(void)
{
    stats_t s = {
        .misses = 0, .worst_period_us = 100230, .worst_exec_us = 850, .worst_redraw_us = 21000,
        .cpu_pct = { 2.1f, 4.0f, 0.1f, 1.2f, 0.3f },
        .stack_free = { 2900, 2600, 1900, 2400, 1500 },
        .heap_free = 182000, .backlog = 0, .dropped = 0,
    };
    proto_stats(buf, sizeof buf, 13, 130000, &s);
    TEST_ASSERT_EQUAL_STRING(
        "{\"v\":1,\"seq\":13,\"t_ms\":130000,\"misses\":0,\"worst_period_us\":100230,"
        "\"worst_exec_us\":850,\"worst_redraw_us\":21000,"
        "\"cpu\":{\"ctrl\":2.1,\"display\":4.0,\"cmd\":0.1,\"mqtt_pub\":1.2,\"stats\":0.3},"
        "\"stack_free\":{\"ctrl\":2900,\"display\":2600,\"cmd\":1900,\"mqtt_pub\":2400,\"stats\":1500},"
        "\"heap_free\":182000,\"backlog\":0,\"dropped\":0}", buf);
}

static void test_reply_matches_the_plan(void)
{
    proto_reply(buf, sizeof buf, 4, "set water_on 30", true, "water_on 30");
    TEST_ASSERT_EQUAL_STRING("{\"v\":1,\"seq\":4,\"cmd\":\"set water_on 30\",\"ok\":true,"
                             "\"msg\":\"water_on 30\"}", buf);
}

static void test_reply_escapes_host_text(void)
{
    proto_reply(buf, sizeof buf, 1, "say \"hi\"\\\n", false, "unknown command");
    TEST_ASSERT_EQUAL_STRING("{\"v\":1,\"seq\":1,\"cmd\":\"say \\\"hi\\\"\\\\\\u000a\",\"ok\":false,"
                             "\"msg\":\"unknown command\"}", buf);
}

static void test_too_small_buffer_returns_minus_one(void)
{
    telemetry_t t = { 0 };
    TEST_ASSERT_EQUAL_INT(-1, proto_telemetry(buf, SMALL_LEN, 1, 1, &t));
    TEST_ASSERT_EQUAL_INT(-1, proto_reply(buf, SMALL_LEN, 1, "status", true, "ok"));
}

/* ---- Commands ---- */

static void test_parse_status(void)
{
    parsed_cmd_t c;
    TEST_ASSERT_TRUE(proto_parse_cmd("status", &c));
    TEST_ASSERT_EQUAL_INT(CMD_STATUS, c.type);
    TEST_ASSERT_TRUE(proto_parse_cmd("  status\r\n", &c));
}

static void test_parse_period_and_load(void)
{
    parsed_cmd_t c;
    TEST_ASSERT_TRUE(proto_parse_cmd("period 2000", &c));
    TEST_ASSERT_EQUAL_INT(CMD_PERIOD, c.type);
    TEST_ASSERT_EQUAL_INT32(2000, c.value);

    TEST_ASSERT_TRUE(proto_parse_cmd("load 80", &c));
    TEST_ASSERT_EQUAL_INT(CMD_LOAD, c.type);
    TEST_ASSERT_EQUAL_INT32(80, c.value);
}

static void test_parse_set(void)
{
    parsed_cmd_t c;
    TEST_ASSERT_TRUE(proto_parse_cmd("set water_on 30", &c));
    TEST_ASSERT_EQUAL_INT(CMD_SET, c.type);
    TEST_ASSERT_EQUAL_STRING("water_on", c.name);
    TEST_ASSERT_EQUAL_INT32(30, c.value);

    TEST_ASSERT_TRUE(proto_parse_cmd("set water_off -5", &c));
    TEST_ASSERT_EQUAL_INT32(-5, c.value);
}

static void test_parse_refuses_bad_commands(void)
{
    parsed_cmd_t c;
    const char *bad[] = {
        "",                             /* empty */
        "   ",                          /* only spaces */
        "water",                        /* unknown word */
        "STATUS",                       /* words are lower case */
        "status now",                   /* status takes nothing */
        "period",                       /* missing value */
        "period abc",                   /* not a number */
        "period 20x",                   /* trailing junk */
        "period 1 2",                   /* too many values */
        "period 99999999999",           /* doesn't fit in 32 bits */
        "load",                         /* missing value */
        "set water_on",                 /* missing value */
        "set",                          /* missing name */
        "set water_on 30 40",           /* too many values */
        "set a_name_that_is_much_too_long 1",
        "set water_on 30 and then some more text to make this line longer than sixty-four",
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        TEST_ASSERT_FALSE_MESSAGE(proto_parse_cmd(bad[i], &c), bad[i]);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_telemetry_matches_the_plan);
    RUN_TEST(test_telemetry_sad_reason);
    RUN_TEST(test_pump_event_matches_the_plan);
    RUN_TEST(test_mood_event);
    RUN_TEST(test_boot_event);
    RUN_TEST(test_stats_matches_the_plan);
    RUN_TEST(test_reply_matches_the_plan);
    RUN_TEST(test_reply_escapes_host_text);
    RUN_TEST(test_too_small_buffer_returns_minus_one);
    RUN_TEST(test_task_names);
    RUN_TEST(test_parse_status);
    RUN_TEST(test_parse_period_and_load);
    RUN_TEST(test_parse_set);
    RUN_TEST(test_parse_refuses_bad_commands);
    return UNITY_END();
}
