#pragma once
#include <string>
#include <array>
#include "constants.h"

void apply_search_mask(std::array<std::array<bool,NUMBER_OF_LEVELS>,10>& mask, MASK_MODE_t mask_mode, const std::string& op, int value);
void clean_up_whitespace(std::string &message);
bool ask_int(std::string message, int& dest, bool& repeat);
void ask_char(std::string message, char& dest, bool& repeat);
void ask_yn(std::string message, bool& dest);
bool check_validity_of_operator(std::string &op);