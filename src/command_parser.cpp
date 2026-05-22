#include "orderbook/command_parser.hpp"

#include <sstream>
#include <stdexcept>

namespace {
void normalize_alias(Command& cmd) {
    if (cmd.verb == "ADD" || cmd.verb == "NEW") {
        cmd.verb = "LIMIT";
    } else if (cmd.verb == "DELETE" || cmd.verb == "DEL" || cmd.verb == "REMOVE") {
        cmd.verb = "CANCEL";
    } else if (cmd.verb == "REPLACE" || cmd.verb == "UPDATE") {
        cmd.verb = "MODIFY";
    }
}
}

Command CommandParser::parse(const std::string& line) {
    Command cmd;
    std::istringstream iss(line);
    std::string tok;
    iss >> tok;
    if (tok.empty() || tok[0] == '#') return cmd; // blank or comment

    // SEQ prefix: SEQ <seq_no> <timestamp_ns> <verb> <args...>
    // MD prefix accepts market-data-style aliases: ADD/DELETE/REPLACE.
    if (tok == "SEQ" || tok == "MD") {
        std::string seq_s, ts_s;
        if (!(iss >> seq_s >> ts_s >> cmd.verb)) return cmd;
        try {
            cmd.seq = std::stoull(seq_s);
            cmd.ts  = std::stoll(ts_s);
        } catch (...) { return cmd; }
    } else {
        cmd.verb = tok;
    }

    std::string arg;
    while (iss >> arg) cmd.args.push_back(arg);
    normalize_alias(cmd);
    return cmd;
}

Side CommandParser::parse_side(const std::string& s) {
    if (s == "B" || s == "BUY")  return Side::Buy;
    if (s == "S" || s == "SELL") return Side::Sell;
    throw std::invalid_argument("Bad side: " + s);
}
