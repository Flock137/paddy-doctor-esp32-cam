#include "protocol.h"
#include <cassert>
#include <initializer_list>
#include <cstring>
int main() {
    Prediction p{};
    assert(parsePrediction("RESULT,4,92", p) && p.classId == 4 && p.confidence == 92);
    assert(parsePrediction("RESULT,0,0", p));
    assert(parsePrediction("RESULT,9,100", p));
    for (const char* s : {"RESULT,10,99","RESULT,4,101","RESULT,4,-1","RESULT,4,92x",
                         "RESULT,4","RESULT,4,","RESULT,,92","RESULT,4,9999",
                         "ERROR,AUTH","", "RESULT,4,92,1"}) {
        assert(!parsePrediction(s,p));
    }
    assert(!parsePrediction(nullptr,p));
    assert(std::strcmp(diseaseName(8),"normal") == 0);
}
