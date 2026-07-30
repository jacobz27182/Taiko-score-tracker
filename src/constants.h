#pragma once
#include <string>
#define NUMBER_OF_LEVELS 7
#define ARE_WE_HERE_YET cout << "here" << endl 

const std::string HLINE = "___________________________________";
const std::string YOU = "zzykrkv: ";

typedef bool MASK_MODE_t;
constexpr MASK_MODE_t MASK_MODE_STAR = false;
constexpr MASK_MODE_t MASK_MODE_LEVEL = true;