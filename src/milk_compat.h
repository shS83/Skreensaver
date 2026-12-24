#pragma once
#include <string>

namespace Milk {
// Only used after projectM rejects the original. Keep edits in memory.
inline bool repairLegacyCode(std::string &data) {
    bool changed=false;
    for (const char *newline : {"\n","\r\n"}) {
        const std::string split=std::string("above(Treb,t")+newline+"per_pixel_2=reb_Att)";
        auto pos=data.find(split);
        if (pos!=std::string::npos && data.find("per_pixel_3=")==std::string::npos) {
            data.replace(pos,split.size(),"above(Treb,treb_Att)");
            changed=true;
        }
    }
    // A redundant unary plus after multiplication trips some shader parsers.
    const std::string token="*+saturate(";
    for (auto pos=data.find(token);pos!=std::string::npos;pos=data.find(token,pos+1)) {
        data.erase(pos+1,1);
        changed=true;
    }
    return changed;
}
}
