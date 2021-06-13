cmake_policy(SET "CMP0048" NEW)

project("temp_man" VERSION "1.0.0" LANGUAGES CXX)

cmake_minimum_required(VERSION 3.19)

add_subdirectory(third_party)

add_subdirectory(src)
