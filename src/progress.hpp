#ifndef PROGRESS_HPP
#define PROGRESS_HPP

#include <cstddef>
#include <iostream>
#include <string>

namespace geospatial {

// One line of the console going from 0 to 100 %, then "<name>: done". A bar opened during another one shares its line.
class Progress {
public:
    Progress(const std::string& name, std::size_t total) : outer_(current_), name_(name), total_(total) {
        current_ = this;
        show(0);
    }
    Progress(const Progress&) = delete;
    Progress& operator=(const Progress&) = delete;

    ~Progress() {
        current_ = outer_;
        if (outer_ == nullptr) print(name_ + (percent_ == 100 ? ": done" : ": stopped")), std::cout << std::endl;
    }

    void show(std::size_t done) {
        done_ = done;
        const int percent = total_ == 0 ? 100 : static_cast<int>(done * 100 / total_);
        if (percent == percent_) return;
        percent_ = percent;
        const std::string before = outer_ == nullptr ? "" : outer_->name_ + " " + std::to_string(outer_->percent_) + "% > ";
        const std::string bar = std::string(percent / 5, '#') + std::string(20 - percent / 5, '-');
        print(before + name_ + " [" + bar + "] " + std::to_string(percent) + "%");
    }

    void next() { show(done_ + 1); }

private:
    static void print(std::string line) {
        line.resize(79, ' ');  // erases the line before, and never goes to a second line
        std::cout << '\r' << line << std::flush;
    }

    static inline Progress* current_ = nullptr;
    Progress* outer_;
    std::string name_;
    std::size_t total_;
    std::size_t done_ = 0;
    int percent_ = -1;
};

}  // namespace geospatial

#endif  // PROGRESS_HPP
