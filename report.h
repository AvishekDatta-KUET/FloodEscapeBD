#pragma once
#include "simulation.h"
#include <string>
#include <vector>

const char* const OUTPUT_FOLDER     = "flood_output";
const char* const DEFAULT_HTML_NAME = "flood_report";

struct LbRow
{
    int scen = 0, score = 0, ticks = 0;
    std::string name;
};

class ReportExporter
{
    struct PrioRow
    {
        std::string label;
        double risk = 0;
        int pop = 0, level = 0;
        double slack = 0;
    };
    struct Frame
    {
        bool valid = false;
        int tick = 0;
        double level = 0;
        std::string depth, blocked;
        std::vector<int> pop;
        std::vector<int> boats, route;
        std::vector<std::vector<int> > shelters;
        long long st[11];
        std::vector<PrioRow> prio;
        Frame()
        {
            for (int i = 0; i < 11; ++i) st[i] = 0;
        }
    };
    std::vector<Frame> frames_;

    std::vector<std::pair<int, std::string> > cleanEvents(const Simulation& sim) const;
    bool writeDashboard(Simulation& sim, const std::string& player, const std::vector<LbRow>& board,
                        const std::vector<std::string>& files, const std::string& path) const;
    void writeCsvs(Simulation& sim, const std::vector<LbRow>& board) const;
    void writeSvg(Simulation& sim, const std::string& path) const;
    void writeSummary(Simulation& sim, const std::string& player, const std::vector<std::string>& files) const;
    void writeText(Simulation& sim, const std::string& player, const std::vector<std::string>& card) const;
public:
    static const char* dir()
    {
        return OUTPUT_FOLDER;
    }
    static std::string cleanName(const std::string& raw);
    void clear()
    {
        frames_.clear();
    }
    void record(Simulation& sim);
    int frameCount() const
    {
        return (int)frames_.size();
    }

    bool exportAll(Simulation& sim, const std::string& player, const std::vector<LbRow>& board,
                   const std::vector<std::string>& card, const std::string& htmlName,
                   std::string& dashboardPath, std::string& err);
    static void openFile(const std::string& path);
};
