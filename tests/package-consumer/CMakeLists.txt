cmake_minimum_required(VERSION 3.21)
project(ParakeetASRConsumer LANGUAGES CXX)

find_package(ParakeetASR CONFIG REQUIRED)

add_executable(parakeet-consumer main.cpp)
target_link_libraries(parakeet-consumer PRIVATE Parakeet::ASR Parakeet::Converter)
