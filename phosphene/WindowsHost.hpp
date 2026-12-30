#pragma once
#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

struct WindowsApartment {
 WindowsApartment();
 ~WindowsApartment();
 bool active=false;
};
std::filesystem::path windowsPlayerDirectory();
std::vector<unsigned char> windowsImage(const std::string&,int&,int&);

struct Monitor {
 struct Capture;
 std::shared_ptr<Capture> capture;
 std::array<float,4096> history{};
 std::array<std::array<float,4096>,2> stereo{};
 size_t pos=0;
 float peak=0;
 double idle=0;
 void open(const std::string&);
 void poll(std::array<float,4096>&,float,double);
};
