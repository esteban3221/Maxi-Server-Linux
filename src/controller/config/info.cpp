#include "controller/config/info.hpp"
#include "config/version.hpp"
#include "shared/global.hpp"

#include <string>

namespace
{
std::string trim_copy(std::string s)
{
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ' || s.back() == '\t'))
        s.pop_back();
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t'))
        ++start;
    return s.substr(start);
}
} // namespace

Info::Info(adw::Widget &parent)
    : VInfo(parent)
{
    init_data();
}

void Info::init_data()
{
    const std::string parent = "cat /sys/devices/virtual/dmi/id/";
    const std::string vendor = trim_copy(Global::System::exec((parent + "board_vendor 2>/dev/null").c_str()));
    const std::string product = trim_copy(Global::System::exec((parent + "product_name 2>/dev/null").c_str()));

    std::string modelo = vendor.empty()
                             ? trim_copy(Global::System::exec("cat /proc/device-tree/model 2>/dev/null"))
                             : trim_copy(vendor + " " + product);

    set_info_value(0, trim_copy(Global::System::exec("cat /etc/hostname 2>/dev/null")));
    set_info_value(1, modelo);
    set_info_value(2, trim_copy(Global::System::exec("lscpu | grep -E 'Nombre del modelo|Model name' | awk -F': ' '{print $2}'")));
    set_info_value(3, trim_copy(Global::System::exec("grep MemTotal /proc/meminfo | awk '{printf \"%.2f GB\", $2/1024/1024}'")));
    set_info_value(4, trim_copy(Global::System::exec("lsblk -o SIZE -b | head -2 | tail -1 | awk '{printf \"%.1f GB\", $1/1024/1024/1024}'")));
    set_info_value(5, Maxicajero::Version::getVersion() + "+" + std::to_string(Maxicajero::Version::getBuild()));
}