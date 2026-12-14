#pragma once

#include <set>
#include <string>
#include <vector>

namespace s2m_dlgview
{
    inline bool shown(bool in_viewport, bool visible) { return in_viewport && visible; }

    // The mission (lower case) a dialog answer SID belongs to, if it is one of `missions`: answer SIDs start with the
    // mission id and an underscore (e12_mq01_dialog_yanovstart_prypat_65211 -> e12_mq01). Mission ids hold
    // underscores themselves (ancq01_p), so every prefix that ends before an underscore is tried.
    inline std::string mission_of(const std::string& answer, const std::set<std::string>& missions)
    {
        for (size_t p = answer.find('_'); p != std::string::npos && p > 0; p = answer.find('_', p + 1))
            if (missions.count(answer.substr(0, p))) return answer.substr(0, p);
        return {};
    }

    // A dialog with no way out for a joiner: answers are on screen and EVERY one belongs to a mission that only runs
    // on the host (qmuteq). A trader or quest giver also shows ordinary answers (trade, goodbye): those stay usable.
    inline bool host_only(const std::vector<std::string>& answers, const std::set<std::string>& missions, std::string& which)
    {
        which.clear();
        if (answers.empty() || missions.empty()) return false;
        std::string first;
        for (const std::string& a : answers)
        {
            std::string m = mission_of(a, missions);
            if (m.empty()) return false;
            if (first.empty()) first = m;
        }
        which = first;
        return true;
    }
}
