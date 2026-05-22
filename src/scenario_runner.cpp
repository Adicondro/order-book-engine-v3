#include "orderbook/scenario_runner.hpp"

#include "orderbook/command_parser.hpp"

#include <iostream>
#include <string>

ScenarioRunner::ScenarioRunner(bool enable_gap_detection)
    : gap_detect_(enable_gap_detection), last_seq_(0) {}

bool ScenarioRunner::run_command(OrderBook& book, const Command& cmd) {
    if (cmd.verb.empty()) return true;

    // Gap detection for replay mode
    if (gap_detect_ && cmd.seq > 0) {
        if (last_seq_ > 0 && cmd.seq != last_seq_ + 1) {
            std::cout << "GAP_DETECTED expected=" << (last_seq_ + 1)
                      << " got=" << cmd.seq << "\n";
        }
        last_seq_ = cmd.seq;
    }

    try {
        if (cmd.verb == "LIMIT") {
            if (cmd.args.size() < 4) { usage("LIMIT id side price qty"); return true; }
            book.add_limit_order(
                std::stoull(cmd.args[0]),
                CommandParser::parse_side(cmd.args[1]),
                std::stoll(cmd.args[2]),
                std::stoll(cmd.args[3]),
                cmd.seq,
                cmd.ts);
        } else if (cmd.verb == "MARKET") {
            if (cmd.args.size() < 3) { usage("MARKET id side qty"); return true; }
            book.add_market_order(
                std::stoull(cmd.args[0]),
                CommandParser::parse_side(cmd.args[1]),
                std::stoll(cmd.args[2]),
                cmd.seq,
                cmd.ts);
        } else if (cmd.verb == "IOC") {
            if (cmd.args.size() < 4) { usage("IOC id side price qty"); return true; }
            book.add_ioc_order(
                std::stoull(cmd.args[0]),
                CommandParser::parse_side(cmd.args[1]),
                std::stoll(cmd.args[2]),
                std::stoll(cmd.args[3]),
                cmd.seq,
                cmd.ts);
        } else if (cmd.verb == "FOK") {
            if (cmd.args.size() < 4) { usage("FOK id side price qty"); return true; }
            book.add_fok_order(
                std::stoull(cmd.args[0]),
                CommandParser::parse_side(cmd.args[1]),
                std::stoll(cmd.args[2]),
                std::stoll(cmd.args[3]),
                cmd.seq,
                cmd.ts);
        } else if (cmd.verb == "CANCEL") {
            if (cmd.args.empty()) { usage("CANCEL id"); return true; }
            book.cancel_order(std::stoull(cmd.args[0]), cmd.seq, cmd.ts);
        } else if (cmd.verb == "MODIFY") {
            if (cmd.args.size() < 2) { usage("MODIFY id qty"); return true; }
            book.modify_order(
                std::stoull(cmd.args[0]),
                std::stoll(cmd.args[1]),
                cmd.seq,
                cmd.ts);
        } else if (cmd.verb == "PRINT") {
            book.print_book();
        } else if (cmd.verb == "PRINT_L3") {
            book.print_l3_book();
        } else if (cmd.verb == "SNAPSHOT") {
            auto snap = book.snapshot();
            std::cout << "SNAPSHOT seq=" << snap.seq
                      << " bids=" << snap.bids.size()
                      << " asks=" << snap.asks.size() << "\n";
            for (auto& [px, qty] : snap.asks)
                std::cout << "  ASK " << px << " " << qty << "\n";
            for (auto& [px, qty] : snap.bids)
                std::cout << "  BID " << px << " " << qty << "\n";
        } else if (cmd.verb == "CLEAR") {
            book.clear();
        } else if (cmd.verb == "CHECK") {
            bool ok = book.check_invariants();
            if (ok) std::cout << "INVARIANTS_OK\n";
        } else if (cmd.verb == "HELP") {
            print_help();
        } else if (cmd.verb == "EXIT" || cmd.verb == "QUIT") {
            return false;
        } else {
            std::cerr << "UNKNOWN_CMD verb=" << cmd.verb << "\n";
        }
    } catch (const std::exception& e) {
        std::cerr << "PARSE_ERROR " << e.what() << "\n";
    }
    return true;
}

void ScenarioRunner::usage(const char* s) {
    std::cerr << "USAGE: " << s << "\n";
}

void ScenarioRunner::print_help() {
    std::cout <<
        "Basic:\n"
        "  LIMIT  id B|S price qty\n"
        "  ADD    id B|S price qty    (market-data alias for LIMIT)\n"
        "  MARKET id B|S qty\n"
        "  IOC    id B|S price qty\n"
        "  FOK    id B|S price qty\n"
        "  CANCEL id\n"
        "  DELETE id                  (market-data alias for CANCEL)\n"
        "  MODIFY id qty\n"
        "  REPLACE id qty             (market-data alias for MODIFY)\n"
        "  PRINT | PRINT_L3 | SNAPSHOT | CLEAR | CHECK | HELP | EXIT\n"
        "Replay prefix:\n"
        "  SEQ <seq_no> <ts_ns> <verb> <args...>\n"
        "  MD  <seq_no> <ts_ns> <ADD|DELETE|REPLACE> <args...>\n";
}

void run_stream(OrderBook& book, std::istream& in, bool interactive,
                bool gap_detect) {
    ScenarioRunner runner(gap_detect);
    std::string line;
    while (true) {
        if (interactive) std::cout << "> " << std::flush;
        if (!std::getline(in, line)) break;
        Command cmd = CommandParser::parse(line);
        if (!runner.run_command(book, cmd)) break;
    }
}
