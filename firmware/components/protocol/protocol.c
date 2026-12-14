/*
 * protocol.c – Builds our JSON messages and parses the host's text commands.
 *
 * Every message is built with snprintf into the caller's buffer, through a
 * small writer that remembers if the buffer ran out. The JSON keys live in the
 * format strings below; this is the only file that uses them. The message
 * formats are in docs/03-initial-plan.md ("Host protocol").
 */
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "protocol.h"

#define COUNT(table) (sizeof(table) / sizeof((table)[0]))
#define NAME(table, i) ((unsigned)(i) < COUNT(table) ? (table)[i] : UNKNOWN_NAME)

#define UNKNOWN_NAME   "?"
#define DECIMAL        10
#define CMD_TEXT_MAX   64     /* longest command line accepted, plus '\0' */
#define CMD_SEPARATORS " \t\r\n"
#define FIRST_PRINTABLE ' '   /* characters below this are escaped as \u00XX */

/* Command words (H5). */
#define WORD_PERIOD "period"
#define WORD_SET    "set"
#define WORD_STATUS "status"
#define WORD_LOAD   "load"

/* The names sent in JSON, indexed by each enum. */
static const char *const MOOD_NAMES[] = {
    [MOOD_HAPPY] = "happy", [MOOD_OKAY] = "okay", [MOOD_SAD] = "sad", [MOOD_DEAD] = "dead",
};
static const char *const REASON_NAMES[] = {
    [REASON_NONE] = "",          [REASON_THIRSTY] = "thirsty", [REASON_SOGGY] = "soggy",
    [REASON_HOT] = "hot",        [REASON_COLD] = "cold",       [REASON_DARK] = "dark",
    [REASON_BRIGHT] = "bright",
};
static const char *const PUMP_NAMES[] = {
    [PUMP_IDLE] = "idle", [PUMP_WATERING] = "watering", [PUMP_LOCKOUT] = "lockout",
};
static const char *const EVENT_NAMES[] = {
    [EVENT_BOOT] = "boot", [EVENT_MOOD] = "mood", [EVENT_PUMP] = "pump",
};
static const char *const TASK_NAMES[] = {
    [TASK_CTRL] = "ctrl",         [TASK_DISPLAY] = "display", [TASK_CMD] = "cmd",
    [TASK_MQTT_PUB] = "mqtt_pub", [TASK_STATS] = "stats",
};

/* ---- Writer: appends to a fixed buffer, and fails once it is full ---- */

typedef struct {
    char  *buf;
    size_t len;
    size_t pos;
    bool   full;
} writer_t;

static void put(writer_t *w, const char *fmt, ...)
{
    if (w->full) return;
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(w->buf + w->pos, w->len - w->pos, fmt, args);
    va_end(args);
    if (n < 0 || (size_t)n >= w->len - w->pos) {
        w->full = true;
        return;
    }
    w->pos += n;
}

/* Writes s as a JSON string, in quotes, escaping anything that would break it. */
static void put_string(writer_t *w, const char *s)
{
    put(w, "\"");
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') {
            put(w, "\\%c", c);
        } else if (c < FIRST_PRINTABLE) {
            put(w, "\\u%04x", c);
        } else {
            put(w, "%c", c);
        }
    }
    put(w, "\"");
}

static int finish(writer_t *w)
{
    return w->full ? -1 : (int)w->pos;
}

/* Every message from the device starts with the version and sequence number. */
static void put_header(writer_t *w, uint32_t seq)
{
    put(w, "{\"v\":%d,\"seq\":%lu", PROTO_VERSION, (unsigned long)seq);
}

/* ---- Builders ---- */

int proto_telemetry(char *buf, size_t len, uint32_t seq, uint32_t t_ms, const telemetry_t *t)
{
    writer_t w = { buf, len, 0, false };
    const plant_state_t *p = &t->plant;

    put_header(&w, seq);
    put(&w, ",\"t_ms\":%lu,\"m\":%u,\"l\":%u,\"t\":%.1f", (unsigned long)t_ms,
        p->reading.moisture_pct, p->reading.light_pct, p->reading.temp_c);
    put(&w, ",\"mood\":\"%s\",\"reason\":\"%s\",\"pump\":\"%s\",\"misses\":%lu}",
        NAME(MOOD_NAMES, p->mood), NAME(REASON_NAMES, p->reason), NAME(PUMP_NAMES, p->pump),
        (unsigned long)t->misses);
    return finish(&w);
}

int proto_event(char *buf, size_t len, uint32_t seq, uint32_t t_ms, const event_t *e)
{
    writer_t w = { buf, len, 0, false };

    put_header(&w, seq);
    put(&w, ",\"t_ms\":%lu,\"type\":\"%s\"", (unsigned long)t_ms, NAME(EVENT_NAMES, e->type));
    switch (e->type) {
    case EVENT_BOOT:
        put(&w, ",\"reset\":%ld,\"fw\":\"%s\"", (long)e->boot.reset_reason, FW_VERSION);
        break;
    case EVENT_MOOD:
        put(&w, ",\"from\":\"%s\",\"to\":\"%s\",\"reason\":\"%s\"", NAME(MOOD_NAMES, e->mood.from),
            NAME(MOOD_NAMES, e->mood.to), NAME(REASON_NAMES, e->mood.reason));
        break;
    case EVENT_PUMP:
        put(&w, ",\"from\":\"%s\",\"to\":\"%s\",\"m\":%u", NAME(PUMP_NAMES, e->pump.from),
            NAME(PUMP_NAMES, e->pump.to), e->pump.moisture_pct);
        break;
    }
    put(&w, "}");
    return finish(&w);
}

int proto_stats(char *buf, size_t len, uint32_t seq, uint32_t t_ms, const stats_t *s)
{
    writer_t w = { buf, len, 0, false };

    put_header(&w, seq);
    put(&w, ",\"t_ms\":%lu,\"misses\":%lu,\"worst_period_us\":%lu,\"worst_exec_us\":%lu"
            ",\"worst_redraw_us\":%lu",
        (unsigned long)t_ms, (unsigned long)s->misses, (unsigned long)s->worst_period_us,
        (unsigned long)s->worst_exec_us, (unsigned long)s->worst_redraw_us);

    put(&w, ",\"cpu\":{");
    for (int i = 0; i < TASK_COUNT; i++) {
        put(&w, "%s\"%s\":%.1f", i ? "," : "", TASK_NAMES[i], s->cpu_pct[i]);
    }
    put(&w, "},\"stack_free\":{");
    for (int i = 0; i < TASK_COUNT; i++) {
        put(&w, "%s\"%s\":%lu", i ? "," : "", TASK_NAMES[i], (unsigned long)s->stack_free[i]);
    }
    put(&w, "},\"heap_free\":%lu,\"backlog\":%lu,\"dropped\":%lu}", (unsigned long)s->heap_free,
        (unsigned long)s->backlog, (unsigned long)s->dropped);
    return finish(&w);
}

const char *proto_task_name(task_id_t id)
{
    return NAME(TASK_NAMES, id);
}

int proto_reply(char *buf, size_t len, uint32_t seq, const char *cmd, bool ok, const char *msg)
{
    writer_t w = { buf, len, 0, false };

    put_header(&w, seq);
    put(&w, ",\"cmd\":");
    put_string(&w, cmd);
    put(&w, ",\"ok\":%s,\"msg\":", ok ? "true" : "false");
    put_string(&w, msg);
    put(&w, "}");
    return finish(&w);
}

/* ---- Command parser ---- */

/* Reads a whole word as an int32. False if it isn't one. */
static bool parse_int(const char *word, int32_t *out)
{
    if (!word) return false;
    char *end;
    errno = 0;
    long value = strtol(word, &end, DECIMAL);
    if (end == word || *end != '\0' || errno == ERANGE || value < INT32_MIN || value > INT32_MAX) {
        return false;
    }
    *out = (int32_t)value;
    return true;
}

bool proto_parse_cmd(const char *text, parsed_cmd_t *out)
{
    char line[CMD_TEXT_MAX];
    if (strlen(text) >= sizeof line) return false;
    strcpy(line, text);

    char *rest;
    char *word = strtok_r(line, CMD_SEPARATORS, &rest);
    char *arg1 = strtok_r(NULL, CMD_SEPARATORS, &rest);
    char *arg2 = strtok_r(NULL, CMD_SEPARATORS, &rest);
    char *extra = strtok_r(NULL, CMD_SEPARATORS, &rest);
    if (!word || extra) return false;

    memset(out, 0, sizeof *out);

    if (strcmp(word, WORD_STATUS) == 0) {
        out->type = CMD_STATUS;
        return !arg1;
    }
    if (strcmp(word, WORD_PERIOD) == 0) {
        out->type = CMD_PERIOD;
        return !arg2 && parse_int(arg1, &out->value);
    }
    if (strcmp(word, WORD_LOAD) == 0) {
        out->type = CMD_LOAD;
        return !arg2 && parse_int(arg1, &out->value);
    }
    if (strcmp(word, WORD_SET) == 0) {
        out->type = CMD_SET;
        if (!arg1 || strlen(arg1) >= sizeof out->name) return false;
        strcpy(out->name, arg1);
        return parse_int(arg2, &out->value);
    }
    return false;
}
