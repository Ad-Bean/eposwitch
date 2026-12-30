// Equalizer APO 桥接：把 eposwitch 的 9 段声音 EQ 曲线写给 Equalizer APO，
// 用于非 EPOS 输出（Realtek / 主板 3.5mm / 独立声卡等）。
//
// 做的是"桥"，不是驱动：Equalizer APO 必须以系统方式安装好（含 config 目录）。
// 我们只维护自己的 include 文件 eposwitch_eq.txt，并向 config.txt 追加一行
// `Include: eposwitch_eq.txt`（首次修改前备份 config.txt）。
// 失败（未安装 / 无写权限）一律返回错误原因，由调用方提示，不静默假装生效。
#pragma once
#include <windows.h>
#include <winhttp.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <array>
#include <utility>
#include <cstdio>
#include <cmath>
#include <cwchar>

namespace apoeq {

inline bool FileExists(const std::wstring& p) {
  DWORD a = ::GetFileAttributesW(p.c_str());
  return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

inline std::wstring ConfigDir() {
  // 测试/便携目录覆盖：优先读环境变量 EPOSWITCH_APO_DIR
  wchar_t env[512] = {0};
  DWORD n = ::GetEnvironmentVariableW(L"EPOSWITCH_APO_DIR", env, 512);
  if (n > 0 && n < 512) return std::wstring(env, n);
  static const wchar_t* kCands[] = {
      L"C:\\Program Files\\EqualizerAPO\\config",
      L"C:\\Program Files (x86)\\EqualizerAPO\\config",
  };
  for (const wchar_t* d : kCands) {
    if (FileExists(std::wstring(d) + L"\\config.txt")) return d;
  }
  return L"";
}

inline bool Installed() {
  std::wstring d = ConfigDir();
  return !d.empty() && FileExists(d + L"\\config.txt");
}

// 当前输出端点是否真的挂上了 Equalizer APO。
// 仅"已安装 + 打开了通用输出 EQ"不够：Equalizer APO 只会在 Device Selector 里
// 勾选过的端点注册 APO（FxProperties 里写入 EqualizerAPO 的 Pre/Post-Mix CLSID），
// 没勾的端点（例如只勾了 Realtek 时的蓝牙耳机）根本不会加载它的 DLL → EQ 不生效。
// 这里直接读该端点 FxProperties，检查有没有 EqualizerAPO 1.4.2 的两个 APO CLSID。
inline bool EndpointHasApo(const std::wstring& endpointId) {
  // 端点 ID 形如 {0.0.0.00000000}.{c4b40648-...}，取最后一个 {GUID}
  size_t a = endpointId.rfind(L'{');
  size_t b = endpointId.rfind(L'}');
  if (a == std::wstring::npos || b == std::wstring::npos || b <= a) return false;
  std::wstring guid = endpointId.substr(a, b - a + 1);
  std::wstring path = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\MMDevices\\Audio\\Render\\"
                      + guid + L"\\FxProperties";
  HKEY k = nullptr;
  if (::RegOpenKeyExW(HKEY_LOCAL_MACHINE, path.c_str(), 0, KEY_READ, &k) != ERROR_SUCCESS)
    return false;
  static const wchar_t* kClsid[] = {
      L"{EACD2258-FCAC-4FF4-B36D-419E924A6D79}",   // EqualizerAPO Pre-Mix Class
      L"{EC1CC9CE-FAED-4822-828A-82A81A6F018F}",   // EqualizerAPO Post-Mix Class
  };
  auto hasClsid = [](const wchar_t* s, const wchar_t* c) {
    size_t n = wcslen(c);
    for (const wchar_t* p = s; *p; p++) if (_wcsnicmp(p, c, n) == 0) return true;
    return false;
  };
  bool hit = false;
  for (DWORD idx = 0; !hit; idx++) {
    wchar_t name[256];
    DWORD nameLen = 256, type = 0, cb = 0;
    if (::RegEnumValueW(k, idx, name, &nameLen, nullptr, &type, nullptr, &cb) != ERROR_SUCCESS)
      break;
    if (type != REG_SZ && type != REG_MULTI_SZ) continue;
    if (cb == 0 || cb > 65536) continue;
    std::vector<BYTE> buf(cb + 2, 0);
    if (::RegQueryValueExW(k, name, nullptr, &type, buf.data(), &cb) != ERROR_SUCCESS) continue;
    if (type != REG_SZ && type != REG_MULTI_SZ) continue;
    const wchar_t* s = (const wchar_t*)buf.data();
    size_t n = cb / sizeof(wchar_t);
    // REG_SZ 单串；REG_MULTI_SZ 多串（以空串结尾）——逐个检查
    size_t pos = 0;
    while (pos < n && !hit) {
      size_t len = wcsnlen(s + pos, n - pos);
      if (len == 0) break;
      for (const wchar_t* c : kClsid) if (hasClsid(s + pos, c)) { hit = true; break; }
      pos += len + 1;
      if (type == REG_SZ) break;
    }
  }
  ::RegCloseKey(k);
  return hit;
}

inline bool ReadAll(const std::wstring& path, std::string& out) {
  HANDLE h = ::CreateFileW(path.c_str(), GENERIC_READ,
                           FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h == INVALID_HANDLE_VALUE) return false;
  LARGE_INTEGER li = {};
  if (!::GetFileSizeEx(h, &li) || li.QuadPart < 0 || li.QuadPart > (64 << 20)) {
    ::CloseHandle(h);
    return false;
  }
  out.resize((size_t)li.QuadPart);
  DWORD rd = 0;
  if (!out.empty()) ::ReadFile(h, &out[0], (DWORD)out.size(), &rd, nullptr);
  out.resize(rd);
  ::CloseHandle(h);
  return true;
}

// 原子写（tmp + MoveFileEx）；没有写权限时返回 false 并给出最后错误
inline bool WriteAllAtomic(const std::wstring& path, const std::string& data) {
  std::wstring tmp = path + L".eposwitch.tmp";
  HANDLE h = ::CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h == INVALID_HANDLE_VALUE) return false;
  DWORD wr = 0;
  BOOL ok = ::WriteFile(h, data.data(), (DWORD)data.size(), &wr, nullptr) &&
            wr == (DWORD)data.size();
  ::CloseHandle(h);
  if (!ok || !::MoveFileExW(tmp.c_str(), path.c_str(),
                           MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
    ::DeleteFileW(tmp.c_str());
    return false;
  }
  return true;
}

// 确保 config.txt 引用了我们的文件。已引用则直接成功。
// 第一次修改前把原 config.txt 备份成 config.txt.eposwitch.bak（已存在则不覆盖）。
// 把字符串转小写（只处理 ASCII，命令名/设备名匹配够用）
inline std::string LowerAscii(std::string s) {
  for (auto& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
  return s;
}

inline bool EnsureInclude(std::wstring& err) {
  std::wstring dir = ConfigDir();
  if (dir.empty()) { err = L"未检测到 Equalizer APO（找不到 config.txt）"; return false; }
  std::wstring cfg = dir + L"\\config.txt";
  std::string txt;
  if (!ReadAll(cfg, txt)) { err = L"无法读取 config.txt：" + cfg; return false; }
  const bool hasOurs = (txt.find("eposwitch_eq.txt") != std::string::npos);

  // ★ 官方默认 config.txt 自带 `Include: example.txt`，而 example.txt 是官方附带的
  //   "Simple bass boost" 示例（20 Hz +4 dB、45 Hz +2 dB，Q=1）——会在我们的 EQ 之外
  //   再叠一层用户看不见的低音增强（实测 32 Hz 多 +3.4 dB、64 Hz 多 +1.8 dB）。
  //   启用本程序的通用输出 EQ 时把它注释掉（原文件已备份到 config.txt.eposwitch.bak）。
  bool disabledExample = false;
  {
    std::string out;
    size_t pos = 0;
    while (pos <= txt.size()) {
      size_t nl = txt.find('\n', pos);
      std::string line = (nl == std::string::npos) ? txt.substr(pos) : txt.substr(pos, nl - pos);
      std::string eol = (nl == std::string::npos) ? std::string() : std::string("\n");
      pos = (nl == std::string::npos) ? txt.size() + 1 : nl + 1;
      std::string t = line;
      if (!t.empty() && t.back() == '\r') t.pop_back();
      size_t a = t.find_first_not_of(" \t");
      if (a != std::string::npos && t[a] != '#' && t[a] != ';') {
        std::string body = t.substr(a);
        std::string low = LowerAscii(body);
        if (low.rfind("include:", 0) == 0) {
          std::string rest = low.substr(8);
          size_t b = rest.find_first_not_of(" \t");
          if (b != std::string::npos) rest = rest.substr(b);
          while (!rest.empty() && (rest.back() == ' ' || rest.back() == '\t' || rest.back() == '\r')) rest.pop_back();
          if (rest == "example.txt" || rest == "\"example.txt\"") {
            out += "# disabled by eposwitch (official demo bass boost, not part of your EQ): ";
            out += line;
            out += eol;
            disabledExample = true;
            continue;
          }
        }
      }
      out += line;
      out += eol;
    }
    if (disabledExample) txt = out;
  }

  if (hasOurs && !disabledExample) return true;

  std::wstring bak = dir + L"\\config.txt.eposwitch.bak";
  if (!FileExists(bak)) {
    if (!WriteAllAtomic(bak, txt)) { err = L"无法备份 config.txt（目录不可写？请以管理员运行）"; return false; }
  }
  if (!hasOurs) {
    // 追加引用（保留原有内容、换行风格）
    if (!txt.empty() && txt.back() != '\n') txt += "\r\n";
    txt += "\r\n# added by eposwitch: generic output EQ\r\nInclude: eposwitch_eq.txt\r\n";
  }
  if (!WriteAllAtomic(cfg, txt)) {
    err = L"无法写入 config.txt（请以管理员身份运行一次）";
    return false;
  }
  return true;
}

// 读 config.txt，计算"在 Device 段生效前已经对所有/当前设备生效的 Preamp"总负值（dB 正数）。
// ★ Equalizer APO 文档：多个 Preamp 作用于同一通道时**相加**。官方默认 config.txt 第一行就是
//   `Preamp: -6 dB`（给 example.txt 的 4 dB 低音提升留余量）。如果我们再写一个 -4 dB 的
//   preamp，Realtek 就会变成 -10 dB，明显变小声，用户会以为 EQ 把声音弄坏了。
//   所以这里先算已有余量，只在不够时才补差额。
inline double BasePreampHeadroomDb(const std::wstring& device) {
  std::wstring dir = ConfigDir();
  if (dir.empty()) return 0.0;
  std::string txt;
  if (!ReadAll(dir + L"\\config.txt", txt)) return 0.0;
  int wn = ::WideCharToMultiByte(CP_UTF8, 0, device.c_str(), (int)device.size(), nullptr, 0, nullptr, nullptr);
  std::string devu((size_t)(wn > 0 ? wn : 0), '\0');
  if (wn > 0) ::WideCharToMultiByte(CP_UTF8, 0, device.c_str(), (int)device.size(), &devu[0], wn, nullptr, nullptr);
  std::string target = LowerAscii(devu + " " + devu);   // 设备名 / 连接名都算上

  double headroom = 0.0;
  int scope = 0;   // 0 = 全局生效，1 = 命中目标设备，2 = 其他设备（跳过）
  size_t pos = 0;
  while (pos <= txt.size()) {
    size_t nl = txt.find('\n', pos);
    std::string line = (nl == std::string::npos) ? txt.substr(pos) : txt.substr(pos, nl - pos);
    pos = (nl == std::string::npos) ? txt.size() + 1 : nl + 1;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    size_t a = line.find_first_not_of(" \t");
    if (a == std::string::npos) continue;
    line = line.substr(a);
    if (line[0] == '#' || line[0] == ';') continue;
    if (line.find("eposwitch_eq.txt") != std::string::npos) break;   // 我们自己之后的不算
    std::string low = LowerAscii(line);
    if (low.rfind("device:", 0) == 0) {
      std::string rest = line.substr(7);
      // 多个模式用 ';' 分隔；每个模式里的词都必须出现在目标字符串里（不区分大小写）
      bool matched = false;
      size_t p0 = 0;
      while (p0 <= rest.size()) {
        size_t bar = rest.find(';', p0);
        std::string pat = (bar == std::string::npos) ? rest.substr(p0) : rest.substr(p0, bar - p0);
        std::string pl = LowerAscii(pat);
        // 按空白切词
        bool all = true, any = false;
        size_t i = 0;
        while (i < pl.size()) {
          while (i < pl.size() && (pl[i] == ' ' || pl[i] == '\t')) i++;
          size_t j = i;
          while (j < pl.size() && pl[j] != ' ' && pl[j] != '\t') j++;
          if (j > i) {
            std::string w = pl.substr(i, j - i);
            any = true;
            if (w == "all") continue;
            if (target.find(w) == std::string::npos) { all = false; break; }
          }
          i = j;
        }
        if (any && all) { matched = true; break; }
        if (bar == std::string::npos) break;
        p0 = bar + 1;
      }
      scope = matched ? 1 : 2;
    } else if (low.rfind("preamp:", 0) == 0 && scope != 2) {
      const char* num = line.c_str() + 7;
      char* endp = nullptr;
      double v = strtod(num, &endp);
      if (endp != num) headroom += (v < 0.0) ? -v : -v;   // 负值增加余量，正值消耗余量
    }
  }
  if (headroom < 0.0) headroom = 0.0;
  return headroom;
}

// 端点名 → Equalizer APO `Device:` 可匹配的空格分词形式。
// ★ Device 模式由空格分出的词组成，每个词必须出现在
//   "<设备名> <连接名> <GUID>" 里（官方文档）。Windows 端点名是 "连接名 (设备名)"：
//   "Speakers (Realtek(R) Audio)" 的括号不属于任何词，直接照抄会拆出
//   "(Realtek(R)" 和 "Audio)" 这种带括号的词，匹配不到 → 整个 include 不生效！
//   所以把括号/分隔符替换成空格：Speakers Realtek R Audio（每个词都真实存在）。
inline std::wstring NormalizeDeviceToken(const std::wstring& device) {
  std::wstring dev = device;
  for (auto& c : dev) {
    if (c == L'\r' || c == L'\n' || c == L';' || c == L'(' || c == L')' ||
        c == L',' || c == L'[' || c == L']' || c == L'{' || c == L'}') c = L' ';
  }
  std::wstring t; bool sp = false;
  for (auto c : dev) {
    if (c == L' ' || c == L'\t') { if (!sp && !t.empty()) t += L' '; sp = true; }
    else { t += c; sp = false; }
  }
  while (!t.empty() && t.back() == L' ') t.pop_back();
  return t;
}

// 读回 eposwitch_eq.txt 里最后写的 Device 目标（已规范化）；读不到/为空文件返回空。
// 仅用于旧版单曲线升级时的迁移：判断升级前 APO 实际作用在哪台输出上。
inline std::wstring ReadEqFileDevice() {
  std::string raw;
  if (!ReadAll(ConfigDir() + L"\\eposwitch_eq.txt", raw)) return L"";
  size_t pos = 0;
  while (pos < raw.size()) {
    size_t eol = raw.find('\n', pos);
    std::string line = raw.substr(pos, eol == std::string::npos ? std::string::npos : eol - pos);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.rfind("Device:", 0) == 0) {
      std::string dev = line.substr(7);
      size_t s = dev.find_first_not_of(" \t");
      if (s == std::string::npos) return L"";
      dev = dev.substr(s);
      while (!dev.empty() && (dev.back() == ' ' || dev.back() == '\t')) dev.pop_back();
      if (dev == "all" || dev.empty()) return L"";
      int wn = ::MultiByteToWideChar(CP_UTF8, 0, dev.c_str(), (int)dev.size(), nullptr, 0);
      std::wstring w((size_t)(wn > 0 ? wn : 0), L'\0');
      if (wn > 0) ::MultiByteToWideChar(CP_UTF8, 0, dev.c_str(), (int)dev.size(), &w[0], wn);
      return w;
    }
    if (eol == std::string::npos) break;
    pos = eol + 1;
  }
  return L"";
}

// 一个设备的作用块：Device: <名> + Preamp + 9 段 GraphicEQ + Device: all 复位。
// ★ Device 语义（官方文档）：`Device:` 之后的所有命令只对匹配设备生效；模式由空格分
//   的词组成，每个词都要出现在 "<设备名> <连接名> <GUID>" 里。我们写完整端点名，并
//   在文件末尾补 `Device: all` 把作用域复位，避免影响 config.txt 在 Include 之后的行。
inline std::string BuildEqBlock(const std::wstring& device, const double eq[9]) {
  if (device.empty() || !eq) return std::string();
  double mx = 0.0;
  for (int i = 0; i < 9; i++) if (eq[i] > mx) mx = eq[i];
  char b[192];
  std::string out;
  std::wstring dev = NormalizeDeviceToken(device);
  int wn = ::WideCharToMultiByte(CP_UTF8, 0, dev.c_str(), (int)dev.size(), nullptr, 0, nullptr, nullptr);
  std::string devu((size_t)(wn > 0 ? wn : 0), '\0');
  if (wn > 0) ::WideCharToMultiByte(CP_UTF8, 0, dev.c_str(), (int)dev.size(), &devu[0], wn, nullptr, nullptr);
  out += "Device: " + devu + "\r\n";
  // 预放大：取最大正增益做负 preamp，给均衡提升留出不削波余量；
  // 已有全局 preamp 余量（如官方默认 -6 dB）先抵扣，避免重复叠加越调越小声。
  double headroom = BasePreampHeadroomDb(device);
  double need = (mx > 0.0) ? mx : 0.0;
  // 目标：总预放大 = -need（只给均衡最大提升留余量）。
  // 已有全局 preamp（config.txt 默认 -6 dB，原本是给 example.txt 低音增强留的余量，
  // 现在 example 已停用）比 need 大时，补一个正的 Preamp 抵消，否则整体白小声 6 dB；
  // 不足时补负的，防止提升频段削波。多个 Preamp 在 Equalizer APO 里相加。
  double pre = headroom - need;    // 要写的 Preamp 值（dB）
  snprintf(b, sizeof(b), "# existing global preamp: -%.2f dB; this include adds %+.2f dB (total -%.2f dB)\r\n",
           headroom, pre, need);
  out += b;
  if (fabs(pre) > 0.05) {
    snprintf(b, sizeof(b), "Preamp: %.2f dB\r\n", pre);
    out += b;
  }
  static const int kF[9] = {32, 64, 125, 250, 500, 1000, 2000, 4000, 8000};
  out += "GraphicEQ:";
  for (int i = 0; i < 9; i++) {
    snprintf(b, sizeof(b), "%s %d %.2f", i ? ";" : "", kF[i], eq[i]);
    out += b;
  }
  out += "\r\n";
  out += "Device: all\r\n";   // 作用域复位：不影响 config.txt 中 Include 之后的内容
  return out;
}

// 由 9 段 dB 曲线生成单设备 Equalizer APO 配置文本（兼容旧调用/测试）。
// 频段与 eui2 的 9 段 EQ 标签一致：32/64/125/250/500/1k/2k/4k/8k Hz。
inline std::string BuildEqConfig(const std::wstring& device, const double eq[9]) {
  if (device.empty() || !eq) return "# eposwitch: no active generic output EQ (off)\r\n";
  return "# managed by eposwitch (generic output EQ) - do not edit\r\n" + BuildEqBlock(device, eq);
}

// 多设备配置：每个输出一份独立曲线 → 每台一个 Device 块，同一文件里并列。
// 只有写了块的设备会执行处理；其他已挂载的输出直通（平直）。
// devices 为空 → 空生效文件（关闭所有通用输出 EQ）。
inline std::string BuildEqConfigMulti(
    const std::vector<std::pair<std::wstring, std::array<double, 9>>>& devices) {
  if (devices.empty()) return "# eposwitch: no active generic output EQ (off)\r\n";
  std::string out = "# managed by eposwitch (generic output EQ) - do not edit\r\n";
  for (const auto& d : devices) out += BuildEqBlock(d.first, d.second.data());
  return out;
}

// ---- 安装入口：从官方 SourceForge 发布页下载安装包 ----
// 官方 1.4.2 发布目录：https://sourceforge.net/projects/equalizerapo/files/1.4.2/
inline std::wstring OfficialPageUrl() {
  return L"https://sourceforge.net/projects/equalizerapo/files/1.4.2/";
}

// 当前 Release 的三个安装包之一（按架构选）
inline std::wstring InstallerUrl() {
  SYSTEM_INFO si = {};
  ::GetNativeSystemInfo(&si);
  const wchar_t* name = L"EqualizerAPO-x64-1.4.2.exe";
  if (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_ARM64)
    name = L"EqualizerAPO-ARM64-1.4.2.exe";
  else if (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_INTEL)
    name = L"EqualizerAPO-x86-1.4.2.exe";
  return std::wstring(L"https://downloads.sourceforge.net/project/equalizerapo/1.4.2/") + name;
}

// 下载进度回调（done/total 字节；total=0 表示服务器没给 Content-Length）
typedef void (*ProgressFn)(unsigned long long done, unsigned long long total, void* ctx);

// WinHTTP 下载（跟随重定向、走系统代理、限 100MB）；落盘后校验 MZ 头。
inline bool DownloadInstaller(const std::wstring& dest, std::wstring& err,
                              ProgressFn prog = nullptr, void* ctx = nullptr) {
  std::wstring url = InstallerUrl();
  URL_COMPONENTS uc = {};
  uc.dwStructSize = sizeof(uc);
  wchar_t host[256] = {0}, path[1024] = {0};
  uc.lpszHostName = host; uc.dwHostNameLength = 255;
  uc.lpszUrlPath = path;  uc.dwUrlPathLength = 1023;
  if (!::WinHttpCrackUrl(url.c_str(), (DWORD)url.size(), 0, &uc)) {
    err = L"URL 解析失败"; return false;
  }
  HINTERNET ses = ::WinHttpOpen(L"eposwitch/1.0 (Equalizer APO bridge)",
                                WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (!ses) { err = L"WinHttpOpen 失败"; return false; }
  ::WinHttpSetTimeouts(ses, 15000, 15000, 30000, 30000);
  HINTERNET con = ::WinHttpConnect(ses, host, uc.nPort, 0);
  HINTERNET req = con ? ::WinHttpOpenRequest(con, L"GET", path, nullptr,
                        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                        (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0) : nullptr;
  bool ok = false;
  if (req) {
    DWORD pol = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    ::WinHttpSetOption(req, WINHTTP_OPTION_REDIRECT_POLICY, &pol, sizeof(pol));
    if (::WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                             WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        ::WinHttpReceiveResponse(req, nullptr)) {
      DWORD status = 0, sl = sizeof(status);
      ::WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status, &sl, WINHTTP_NO_HEADER_INDEX);
      if (status == 200) {
        unsigned long long totalLen = 0;
        {
          wchar_t cl[32] = {0}; DWORD cl2 = sizeof(cl); DWORD idx = 0;
          if (::WinHttpQueryHeaders(req, WINHTTP_QUERY_CONTENT_LENGTH,
                                    WINHTTP_HEADER_NAME_BY_INDEX, cl, &cl2, &idx))
            totalLen = (unsigned long long)_wtoi64(cl);
        }
        std::wstring tmp = dest + L".part";
        HANDLE h = ::CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                 FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
          DWORD total = 0;
          std::vector<unsigned char> buf(65536);
          bool io = true;
          for (;;) {
            DWORD avail = 0;
            if (!::WinHttpQueryDataAvailable(req, &avail)) { io = false; break; }
            if (avail == 0) break;
            if (avail > buf.size()) avail = (DWORD)buf.size();
            DWORD rd = 0;
            if (!::WinHttpReadData(req, buf.data(), avail, &rd) || rd == 0) { io = false; break; }
            DWORD wr = 0;
            if (!::WriteFile(h, buf.data(), rd, &wr, nullptr) || wr != rd) { io = false; break; }
            total += rd;
            if (prog) prog(total, totalLen, ctx);
            if (total > (100u << 20)) { io = false; err = L"文件过大"; break; }
          }
          ::CloseHandle(h);
          if (io && total > (1u << 20)) {
            // 校验 PE 头（MZ）后再接管文件名
            HANDLE c = ::CreateFileW(tmp.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                     OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            unsigned char hdr[2] = {0, 0}; DWORD hr = 0;
            if (c != INVALID_HANDLE_VALUE) {
              ::ReadFile(c, hdr, 2, &hr, nullptr);
              ::CloseHandle(c);
            }
            if (hr == 2 && hdr[0] == 'M' && hdr[1] == 'Z' &&
                ::MoveFileExW(tmp.c_str(), dest.c_str(), MOVEFILE_REPLACE_EXISTING)) {
              ok = true;
            } else {
              err = L"下载内容不是有效的安装程序";
            }
          } else {
            if (err.empty()) err = io ? L"下载文件不完整" : L"下载中断";
          }
          if (!ok) ::DeleteFileW(tmp.c_str());
        } else {
          err = L"无法写入临时文件";
        }
      } else {
        wchar_t b[64]; swprintf(b, 64, L"HTTP %lu", (unsigned long)status);
        err = b;
      }
    } else {
      wchar_t b[64]; swprintf(b, 64, L"网络错误 %lu", (unsigned long)::GetLastError());
      err = b;
    }
  } else {
    err = L"无法连接 SourceForge";
  }
  if (req) ::WinHttpCloseHandle(req);
  if (con) ::WinHttpCloseHandle(con);
  ::WinHttpCloseHandle(ses);
  return ok;
}

// 已下载安装包校验（PE 头 + 至少 1MB）；用于复用缓存，避免重复下载
inline bool ValidInstaller(const std::wstring& path) {
  WIN32_FILE_ATTRIBUTE_DATA fad = {};
  if (!::GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad)) return false;
  ULONGLONG sz = ((ULONGLONG)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
  if (sz < (1u << 20) || sz > (100u << 20)) return false;
  HANDLE h = ::CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h == INVALID_HANDLE_VALUE) return false;
  unsigned char hdr[2] = {0, 0}; DWORD rd = 0;
  ::ReadFile(h, hdr, 2, &rd, nullptr);
  ::CloseHandle(h);
  return rd == 2 && hdr[0] == 'M' && hdr[1] == 'Z';
}

// 以管理员身份启动外部程序：先试 runas（弹 UAC）；某些受限环境会直接拒绝
// runas（返回 5），这时退回 open —— 目标 exe 自带 requireAdministrator
// manifest 时 open 同样会触发提权，最终效果一致。
inline bool ShellExecElevated(const std::wstring& exe, const std::wstring& dir, std::wstring& err) {
  auto run = [&](const wchar_t* verb) -> INT_PTR {
    return (INT_PTR)::ShellExecuteW(nullptr, verb, exe.c_str(), nullptr,
                                    dir.empty() ? nullptr : dir.c_str(), SW_SHOWNORMAL);
  };
  INT_PTR r = run(L"runas");
  if (r <= 32) r = run(L"open");
  if (r <= 32) {
    wchar_t b[64]; swprintf(b, 64, L"ShellExecute 失败 (%ld)", (long)r);
    err = b;
    return false;
  }
  return true;
}

// 以管理员身份启动安装包（会弹 UAC）；失败返回 false。
inline bool RunInstaller(const std::wstring& path, std::wstring& err) {
  std::wstring dir;
  size_t p = path.find_last_of(L"\\/");
  if (p != std::wstring::npos) dir = path.substr(0, p);
  return ShellExecElevated(path, dir, err);
}

// Equalizer APO 安装目录（config 的上一级）；找不到返回空
inline std::wstring InstallDir() {
  std::wstring cd = ConfigDir();
  if (!cd.empty()) {
    size_t p = cd.find_last_of(L"\\/");
    if (p != std::wstring::npos) return cd.substr(0, p);
  }
  static const wchar_t* kDirs[] = {
      L"C:\\Program Files\\EqualizerAPO",
      L"C:\\Program Files (x86)\\EqualizerAPO",
  };
  for (const wchar_t* d : kDirs) {
    if (FileExists(d)) return d;
  }
  return L"";
}

// 官方卸载程序路径；未安装或没有 Uninstall.exe 返回空
inline std::wstring UninstallerPath() {
  std::wstring dir = InstallDir();
  if (dir.empty()) return L"";
  std::wstring u = dir + L"\\Uninstall.exe";
  return FileExists(u) ? u : L"";
}

// 以管理员身份启动官方卸载向导（NSIS Uninstall.exe，会弹 UAC）。
// 不传 /S：保留官方卸载向导的确认与重启提示，避免静默卸载到一半没反馈。
inline bool RunUninstaller(std::wstring& err) {
  std::wstring u = UninstallerPath();
  if (u.empty()) {
    err = L"未找到 Equalizer APO 的 Uninstall.exe（可能已被手动移除）";
    return false;
  }
  return ShellExecElevated(u, InstallDir(), err);
}

// Equalizer APO 官方设备选择器（Device Selector）：勾选哪些输出端点挂载 APO。
// 没在它里面勾选的端点（例如蓝牙耳机）不会加载 EqualizerAPO.dll，EQ 在该输出上不生效。
inline std::wstring DeviceSelectorPath() {
  std::wstring dir = InstallDir();
  if (dir.empty()) return L"";
  std::wstring p = dir + L"\\DeviceSelector.exe";
  return FileExists(p) ? p : L"";
}

// 以管理员身份启动 Device Selector（exe 自带 requireAdministrator，仍显式 runas）。
inline bool RunDeviceSelector(std::wstring& err) {
  std::wstring p = DeviceSelectorPath();
  if (p.empty()) {
    err = L"未找到 Equalizer APO 的 DeviceSelector.exe（可能已被手动移除）";
    return false;
  }
  // 工作目录必须是安装目录：DeviceSelector 依赖相对路径找 Qt 插件，
  // 从别处启动会报 "no Qt platform plugin could be initialized"。
  return ShellExecElevated(p, InstallDir(), err);
}

inline bool OpenOfficialPage() {
  HINSTANCE h = ::ShellExecuteW(nullptr, L"open", OfficialPageUrl().c_str(), nullptr, nullptr,
                                SW_SHOWNORMAL);
  return (INT_PTR)h > 32;
}

// 写我们的 include 文件；空 content 表示清空效果（关闭）
inline bool WriteEqFile(const std::string& content, std::wstring& err) {
  if (!EnsureInclude(err)) return false;
  std::wstring p = ConfigDir() + L"\\eposwitch_eq.txt";
  if (!WriteAllAtomic(p, content)) {
    err = L"无法写入 eposwitch_eq.txt（目录不可写？请以管理员运行）";
    return false;
  }
  return true;
}

}  // namespace apoeq
