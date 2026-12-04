// CPU Architecture Simulator (2020)
// A small 8-bit CPU with 4 registers, a flags register, 256 bytes of memory,
// a two-pass assembler and a fetch-decode-execute loop.
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

enum Op : uint8_t {
    HLT = 0x00, LDI = 0x01, LD = 0x02, ST = 0x03, MOV = 0x04,
    ADD = 0x10, SUB = 0x11, AND_ = 0x12, OR_ = 0x13, INC = 0x14, DEC = 0x15, CMP = 0x16,
    JMP = 0x20, JZ = 0x21, JNZ = 0x22, OUT = 0x30
};

struct Flags { bool zero = false, carry = false, negative = false; };

class CPU {
public:
    std::array<uint8_t, 256> mem{};
    std::array<uint8_t, 4> reg{};   // R0..R3
    uint8_t pc = 0;
    Flags flags;
    unsigned long cycles = 0;
    bool trace = false;

    void load(const std::vector<uint8_t>& program) {
        for (size_t i = 0; i < program.size(); ++i) mem[i] = program[i];
    }

    void run(unsigned long limit = 100000) {
        while (cycles < limit) {
            uint8_t opcode = fetch();
            if (trace) dumpState(opcode);
            if (!execute(opcode)) break;
            ++cycles;
        }
    }

private:
    uint8_t fetch() { return mem[pc++]; }

    void setFlags(int result) {
        flags.carry = result > 0xFF || result < 0;
        uint8_t r = static_cast<uint8_t>(result);
        flags.zero = r == 0;
        flags.negative = (r & 0x80) != 0;
    }

    // ALU: every arithmetic/logic instruction goes through here
    uint8_t alu(Op op, uint8_t a, uint8_t b) {
        int r = 0;
        switch (op) {
            case ADD: r = a + b; break;
            case SUB: case CMP: r = a - b; break;
            case AND_: r = a & b; break;
            case OR_: r = a | b; break;
            case INC: r = a + 1; break;
            case DEC: r = a - 1; break;
            default: throw std::runtime_error("bad ALU op");
        }
        setFlags(r);
        return static_cast<uint8_t>(r);
    }

    bool execute(uint8_t opcode) {
        switch (opcode) {
            case HLT: return false;
            case LDI: { uint8_t r = fetch(); reg[r] = fetch(); break; }
            case LD:  { uint8_t r = fetch(); reg[r] = mem[fetch()]; break; }
            case ST:  { uint8_t r = fetch(); mem[fetch()] = reg[r]; break; }
            case MOV: { uint8_t d = fetch(); reg[d] = reg[fetch()]; break; }
            case ADD: case SUB: case AND_: case OR_: {
                uint8_t d = fetch(), s = fetch();
                reg[d] = alu(static_cast<Op>(opcode), reg[d], reg[s]);
                break;
            }
            case CMP: { uint8_t a = fetch(), b = fetch(); alu(CMP, reg[a], reg[b]); break; }
            case INC: case DEC: { uint8_t r = fetch(); reg[r] = alu(static_cast<Op>(opcode), reg[r], 0); break; }
            case JMP: pc = fetch(); break;
            case JZ:  { uint8_t a = fetch(); if (flags.zero) pc = a; break; }
            case JNZ: { uint8_t a = fetch(); if (!flags.zero) pc = a; break; }
            case OUT: std::cout << "OUT: " << int(reg[fetch()]) << "\n"; break;
            default:
                std::cerr << "Illegal opcode 0x" << std::hex << int(opcode) << "\n";
                return false;
        }
        return true;
    }

    void dumpState(uint8_t opcode) const {
        std::cout << "PC=" << int(pc - 1) << " OP=0x" << std::hex << int(opcode) << std::dec
                  << " R0=" << int(reg[0]) << " R1=" << int(reg[1]) << " R2=" << int(reg[2])
                  << " R3=" << int(reg[3]) << " Z=" << flags.zero << " C=" << flags.carry << "\n";
    }
};

// Two-pass assembler: pass 1 records label addresses, pass 2 emits bytes.
class Assembler {
public:
    std::vector<uint8_t> assemble(const std::string& source) {
        std::vector<std::vector<std::string>> lines;
        std::istringstream in(source);
        std::string line;
        uint8_t addr = 0;
        while (std::getline(in, line)) {
            line = line.substr(0, line.find(';'));
            std::vector<std::string> tok = split(line);
            if (tok.empty()) continue;
            if (tok[0].back() == ':') {
                labels[tok[0].substr(0, tok[0].size() - 1)] = addr;
                tok.erase(tok.begin());
                if (tok.empty()) continue;
            }
            addr += static_cast<uint8_t>(tok.size());
            lines.push_back(tok);
        }
        std::vector<uint8_t> out;
        for (auto& tok : lines) {
            auto it = opcodes.find(tok[0]);
            if (it == opcodes.end()) throw std::runtime_error("Unknown instruction: " + tok[0]);
            out.push_back(it->second);
            for (size_t i = 1; i < tok.size(); ++i) out.push_back(operand(tok[i]));
        }
        return out;
    }

private:
    std::map<std::string, uint8_t> labels;
    const std::map<std::string, uint8_t> opcodes = {
        {"HLT", HLT}, {"LDI", LDI}, {"LD", LD}, {"ST", ST}, {"MOV", MOV},
        {"ADD", ADD}, {"SUB", SUB}, {"AND", AND_}, {"OR", OR_}, {"INC", INC},
        {"DEC", DEC}, {"CMP", CMP}, {"JMP", JMP}, {"JZ", JZ}, {"JNZ", JNZ}, {"OUT", OUT}};

    static std::vector<std::string> split(const std::string& s) {
        std::vector<std::string> out;
        std::string cur;
        for (char c : s) {
            if (c == ' ' || c == '\t' || c == ',') { if (!cur.empty()) out.push_back(cur), cur.clear(); }
            else cur += static_cast<char>(toupper(c));
        }
        if (!cur.empty()) out.push_back(cur);
        return out;
    }

    uint8_t operand(const std::string& t) {
        if (t[0] == 'R' && t.size() == 2 && isdigit(t[1])) return static_cast<uint8_t>(t[1] - '0');
        if (labels.count(t)) return labels[t];
        return static_cast<uint8_t>(std::stoi(t, nullptr, 0));
    }
};

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " program.asm [--trace]\n";
        return 1;
    }
    std::ifstream f(argv[1]);
    if (!f) { std::cerr << "Cannot open " << argv[1] << "\n"; return 1; }
    std::stringstream ss;
    ss << f.rdbuf();

    try {
        Assembler as;
        std::vector<uint8_t> program = as.assemble(ss.str());
        std::cout << "Assembled " << program.size() << " bytes\n";
        CPU cpu;
        cpu.trace = argc > 2 && std::string(argv[2]) == "--trace";
        cpu.load(program);
        cpu.run();
        std::cout << "Halted after " << cpu.cycles << " cycles\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
