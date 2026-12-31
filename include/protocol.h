#pragma once

struct Prediction {
    int classId;
    int confidence;
};

bool parsePrediction(const char* text, Prediction& prediction);
const char* diseaseName(int classId);
