#include "protocol.h"
#include <cstring>

static bool readSmallInt(const char*& p, int& value) {
    if (*p < '0' || *p > '9') return false;
    value = 0;
    unsigned digits = 0;
    while (*p >= '0' && *p <= '9') {
        if (++digits > 3) return false;
        value = value * 10 + (*p++ - '0');
    }
    return true;
}

bool parsePrediction(const char* text, Prediction& p) {
    if (!text || std::strncmp(text, "RESULT,", 7) != 0) return false;
    const char* cur = text + 7;
    int id, percent;
    if (!readSmallInt(cur, id) || *cur++ != ',' ||
        !readSmallInt(cur, percent) || *cur != '\0') return false;
    if (id > 9 || percent > 100) return false;
    p = {id, percent};
    return true;
}

const char* diseaseName(int id) {
    static const char* const names[] = {
        "bacterial_leaf_blight", "bacterial_leaf_streak",
        "bacterial_panicle_blight", "blast", "brown_spot",
        "dead_heart", "downy_mildew", "hispa", "normal", "tungro"
    };
    return id >= 0 && id < 10 ? names[id] : "unknown";
}
