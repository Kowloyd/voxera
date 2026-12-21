#include "PresetFormat.h"
#include "../DSP/Common.h"
#include <sstream>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <clocale>

namespace vox
{
float sanitiseValue (int param, float v)
{
    const ParamDef& d = paramDef (param);
    if (! std::isfinite (v)) v = d.defV;
    v = clamp (v, d.minV, d.maxV);
    if (d.kind != PKind::Float) v = std::round (v);
    return v;
}

Preset::Preset() { setDefaults(); }
void Preset::setDefaults() { for (int i = 0; i < NumParams; ++i) values[(size_t) i] = paramDef (i).defV; }
void Preset::set (int param, float v) { if (param >= 0 && param < NumParams) values[(size_t) param] = sanitiseValue (param, v); }

static std::string escape (const std::string& s)
{
    std::string o;
    for (char c : s)
    {
        switch (c)
        {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\t': o += "\\t"; break;
            default: if ((unsigned char) c >= 0x20) o += c;
        }
    }
    return o;
}

static std::string fmtFloat (float v)
{
    // locale-independent formatting
    char buf[64];
    std::snprintf (buf, sizeof (buf), "%.6g", (double) v);
    for (char* c = buf; *c; ++c) if (*c == ',') *c = '.';
    return buf;
}

std::string presetToJson (const Preset& p)
{
    std::string s;
    s.reserve (NumParams * 28);
    s += "{\n  \"format\": \"VOXERA-PRESET\",\n  \"version\": " + std::to_string (kPresetFormatVersion) + ",\n";
    s += "  \"name\": \"" + escape (p.name) + "\",\n";
    s += "  \"category\": \"" + escape (p.category) + "\",\n";
    s += "  \"author\": \"" + escape (p.author) + "\",\n";
    s += "  \"tags\": \"" + escape (p.tags) + "\",\n";
    s += "  \"params\": {\n";
    for (int i = 0; i < NumParams; ++i)
    {
        s += "    \"";
        s += paramDef (i).id;
        s += "\": " + fmtFloat (p.values[(size_t) i]);
        s += i + 1 < NumParams ? ",\n" : "\n";
    }
    s += "  }\n}\n";
    return s;
}

namespace
{
struct Parser
{
    const std::string& t;
    size_t i = 0;
    std::string err;
    explicit Parser (const std::string& text) : t (text) {}

    void ws() { while (i < t.size() && (t[i] == ' ' || t[i] == '\n' || t[i] == '\r' || t[i] == '\t')) ++i; }
    bool eat (char c) { ws(); if (i < t.size() && t[i] == c) { ++i; return true; } return false; }
    bool str (std::string& out)
    {
        ws(); out.clear();
        if (i >= t.size() || t[i] != '"') return false;
        ++i;
        while (i < t.size() && t[i] != '"')
        {
            char c = t[i++];
            if (c == '\\' && i < t.size())
            {
                const char e = t[i++];
                switch (e) { case 'n': out += '\n'; break; case 't': out += '\t'; break; case 'u': i = std::min (t.size(), i + 4); out += '?'; break; default: out += e; }
            }
            else out += c;
        }
        if (i >= t.size()) return false;
        ++i;
        return true;
    }
    bool number (double& v)
    {
        ws();
        const size_t s = i;
        while (i < t.size() && (std::isdigit ((unsigned char) t[i]) || t[i] == '-' || t[i] == '+' || t[i] == '.' || t[i] == 'e' || t[i] == 'E')) ++i;
        if (i == s) return false;
        std::istringstream is (t.substr (s, i - s));
        is.imbue (std::locale::classic());
        is >> v;
        return ! is.fail();
    }
    bool skipValue()
    {
        ws();
        if (i >= t.size()) return false;
        if (t[i] == '"') { std::string d; return str (d); }
        if (t[i] == '{' || t[i] == '[')
        {
            const char open = t[i], close = open == '{' ? '}' : ']';
            int depth = 0;
            while (i < t.size())
            {
                if (t[i] == '"') { std::string d; if (! str (d)) return false; continue; }
                if (t[i] == open) ++depth;
                else if (t[i] == close) { --depth; if (depth == 0) { ++i; return true; } }
                ++i;
            }
            return false;
        }
        while (i < t.size() && t[i] != ',' && t[i] != '}' && t[i] != ']') ++i;
        return true;
    }
};
} // namespace

bool presetFromJson (const std::string& text, Preset& out, std::string* error)
{
    Parser p (text);
    out.setDefaults();
    bool isVoxera = false;
    if (! p.eat ('{')) { if (error) *error = "not a JSON object"; return false; }
    while (true)
    {
        std::string key;
        if (p.eat ('}')) break;
        if (! p.str (key) || ! p.eat (':')) { if (error) *error = "malformed key"; return false; }
        if (key == "format") { std::string v; p.str (v); isVoxera = v == "VOXERA-PRESET"; }
        else if (key == "version") { double v = 1; p.number (v); out.version = (int) v; }
        else if (key == "name") p.str (out.name);
        else if (key == "category") p.str (out.category);
        else if (key == "author") p.str (out.author);
        else if (key == "tags") p.str (out.tags);
        else if (key == "params")
        {
            if (! p.eat ('{')) { if (error) *error = "params must be an object"; return false; }
            while (true)
            {
                if (p.eat ('}')) break;
                std::string id; double v = 0;
                if (! p.str (id) || ! p.eat (':')) { if (error) *error = "malformed param"; return false; }
                if (p.number (v))
                {
                    const int idx = findParam (id.c_str());
                    if (idx >= 0) out.set (idx, (float) v);
                }
                else p.skipValue();
                p.eat (',');
            }
        }
        else p.skipValue();
        p.eat (',');
    }
    if (! isVoxera) { if (error) *error = "missing VOXERA-PRESET marker"; return false; }
    if (out.version > kPresetFormatVersion && error) *error = "preset written by a newer version (loaded best-effort)";
    return true;
}
} // namespace vox
