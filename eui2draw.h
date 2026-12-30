// 新版界面绘制：导航栏 / 顶栏 / 各页面内容
//
// ★ 绘制与命中测试共用 eui2::ComputeLayout()，杜绝坐标错位。
#pragma once
#include "eui2.h"

namespace eui2 {

using namespace eui;   // 引入主题与绘制工具

// ---------------- 连接方式（HSConnection）显示 ----------------
// 实测取值（EPOS H3PRO，2026-12）：
//   Dongle / USB-BT → 2.4 GHz 无线（USB 收发器链路）
//   USB / Wired     → USB 线直连
//   BT / Bluetooth  → 蓝牙直连
// 老代码只认 "Dongle"，其余一律当"蓝牙" —— 插 USB 线时会显示成蓝牙。
inline bool LinkIsDongle(const eposdev::DeviceInfo& d) {
    return d.hsConnection == L"Dongle" || d.hsConnection == L"USB-BT";
}
inline bool LinkIsWired(const eposdev::DeviceInfo& d) {
    return d.hsConnection == L"USB" || d.hsConnection == L"Wired" ||
           _wcsicmp(d.hsConnection.c_str(), L"Wired") == 0 ||
           (d.hsConnection.empty() && d.deviceTypeStr == L"USB");
}
inline std::wstring LinkShort(const AppState& st, const eposdev::DeviceInfo& d) {
    if (LinkIsDongle(d)) return L"2.4G";
    if (LinkIsWired(d))  return st.T(L"有线", L"Wired");
    return st.T(L"蓝牙", L"Bluetooth");
}
inline std::wstring LinkLong(const AppState& st, const eposdev::DeviceInfo& d) {
    if (LinkIsDongle(d)) return L"2.4 GHz";
    if (LinkIsWired(d))  return st.T(L"USB 有线", L"USB wired");
    return st.T(L"蓝牙", L"Bluetooth");
}


// ---------------- 通用小部件 ----------------

// 区块标题
inline void SectionTitle(Graphics& g, REAL x, REAL y, const wchar_t* s, const Font& f) {
    TextLeft(g, x, y, s, f, eui::T().text);
}

// 左标签 + 右控件 的一行基线
inline REAL RowLabelY(int rowTop, int rowH) {
    return (REAL)(rowTop + rowH / 2);
}

// 画一条"标签 : 值"的键值行
inline void KeyValueRow(Graphics& g, REAL x, REAL y, REAL w, REAL h,
                        const wchar_t* label, const std::wstring& value,
                        const Font& fl, const Font& fv, bool alt) {
    const Theme& t = eui::T();
    RectF r(x, y, w, h);
    if (alt) { SolidBrush b(t.surface); g.FillRectangle(&b, r); }
    TextLeft(g, r.X + (REAL)12, r.Y + (REAL)(h / 2 - 9), label, fl, t.textDim);
    StringFormat sf; sf.SetAlignment(StringAlignmentFar); sf.SetLineAlignment(StringAlignmentNear);
    SolidBrush b(t.text);
    RectF vr(r.X + r.Width * 0.45f, r.Y + (REAL)(h / 2 - 9), r.Width * 0.55f - (REAL)12, (REAL)20);
    g.DrawString(value.c_str(), -1, &fv, vr, &sf, (Brush*)&b);
}

// ---------------- 侧边栏 ----------------
inline void DrawSidebar(Graphics& g, AppState& st) {
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    int navW = S(m.navW);
    const Theme& t = eui::T();
    Layout L = ComputeLayout(st);

    SolidBrush bg(t.sidebar);
    g.FillRectangle(&bg, 0, 0, navW, m.h);
    Pen sep(t.border, 1.0f);
    g.DrawLine(&sep, navW, 0, navW, m.h);

    // 应用标识（通用音频面板，不再绑定 EPOS 品牌）
    RectF logo((REAL)S(16), (REAL)S(16), (REAL)S(28), (REAL)S(28));
    FillRound(g, logo, (REAL)9, t.accent);
    Font fLogo = MakeF(S(13), true);
    TextCenter(g, logo, L"♪", fLogo, Color(255, 255, 255, 255));
    Font fApp = MakeF(S(13), true);
    TextLeft(g, S(52), S(22), st.T(L"音频控制台", L"Audio Console"), fApp, t.text);

    // 导航项（动态：EPOS 专属页只在设备在线时出现）
    int y = L.navTop;
    Font fNav = MakeF(S(13));
    int navN = NavVisibleCount(st);
    for (int i = 0; i < navN; i++) {
        const NavDef& nv = NavAt(st, i);
        RectF r((REAL)S(10), (REAL)y, (REAL)(navW - S(20)), (REAL)L.navItemBoxH);
        bool sel = (st.page == nv.page);
        bool hov = (st.hoverId == CID_PAGE_BASE + i);
        if (sel) {
            FillRound(g, r, (REAL)8, t.accentSoft);
            RectF ind(r.X, r.Y + (REAL)10, (REAL)3, r.Height - (REAL)20);
            FillRound(g, ind, (REAL)1.5f, t.accent);
        } else if (hov) {
            // ★ 悬停底色要比卡片更深一档（surface 和 sidebar 太接近，看不出来）
            FillRound(g, r, (REAL)8, t.surfaceHi);
            RectF ind(r.X, r.Y + (REAL)10, (REAL)3, r.Height - (REAL)20);
            FillRound(g, ind, (REAL)1.5f, t.borderHi);
        }
        // 矢量图标（图标 id 跟着 NavDef 走，不会再有数组越界）
        RectF ic(r.X + (REAL)S(11), r.Y + (REAL)((L.navItemBoxH - S(18)) / 2),
                 (REAL)S(18), (REAL)S(18));
        DrawIcon(g, ic, (IconId)nv.icon, sel ? t.accent : (hov ? t.text : t.textDim));
        TextLeftVC(g, RectF(r.X, r.Y, r.Width - (REAL)S(8), r.Height),
                   st.T(nv.zh, nv.en), fNav,
                   sel ? t.text : (hov ? t.text : t.textDim),
                   (REAL)S(38));
        y += L.navItemH;
    }

    // ---- 底部一行：左"服务状态"，右语言图标按钮 ----
    RectF foot((REAL)L.footX, (REAL)L.footY, (REAL)L.footW, (REAL)L.footH);

    // ---- 左下角信息行：EPOS 在线显示耳机，否则显示系统默认输出 ----
    // （顶栏不再放设备选择器 —— 通用面板不该被某款耳机占用顶部空间）
    {
        std::wstring line;
        bool epos = st.eposOnline && !st.devices.empty();
        const eposdev::DeviceInfo* d = nullptr;
        if (epos) {
            int idx = (st.selectedDevice >= 0 && st.selectedDevice < (int)st.devices.size())
                        ? st.selectedDevice : 0;
            d = &st.devices[idx];
        }
        if (d) {
            std::wstring nm = d->deviceDisplayName.empty() ? L"EPOS" : d->deviceDisplayName;
            // "EPOS H3PRO (WIRED) · 有线" 读着重复：去掉 (WIRED) 后缀，只留 "EPOS H3PRO · 有线"
            if (LinkIsWired(*d)) {
                size_t p = nm.find(L" (");
                if (p != std::wstring::npos) nm = nm.substr(0, p);
            }
            line = nm + L" · " + LinkShort(st, *d);
        } else {
            line = st.T(L"输出: ", L"Out: ");
            if (st.endpoints)
                for (const auto& ep : *st.endpoints)
                    if (ep.id == st.currentOutputId) { line += ep.name; break; }
        }
        if (line.size() > 24) line = line.substr(0, 23) + L"…";
        bool hovOut = (st.hoverId == CID_ACTION && st.actionHint == ACT_GOTO_DEV);
        Font fOut = MakeF(S(10));
        REAL tx = foot.X + (REAL)S(2);
        if (d) {
            // 连接状态点（2.4G 绿 / 蓝牙黄）
            // 文字视觉中心实测在 outY+8.5（10px 字体），点跟着文字走
            Dot(g, foot.X + (REAL)S(6), (REAL)(L.outY + S(8)) + (REAL)0.5f, (REAL)S(3),
                (LinkIsDongle(*d) || LinkIsWired(*d)) ? t.success : t.warn);
            tx = foot.X + (REAL)S(14);
        }
        TextLeft(g, tx, (REAL)L.outY, line.c_str(), fOut,
                 (hovOut || d) ? t.text : t.textDim);
    }

    // 左：连接状态
    {
        Font fSm = MakeF(S(10));
        REAL cy = foot.Y + foot.Height / 2;
        // ★ Dot 收的是圆心坐标；实测文字中心正好等于行中心 cy
        Dot(g, foot.X + (REAL)S(5), cy, (REAL)S(3),
            st.pipeReady ? t.success : t.warn);
        TextLeft(g, foot.X + (REAL)S(13), cy - (REAL)S(7),
                 st.pipeReady ? st.T(L"服务已连接", L"Service connected")
                              : st.T(L"服务未连接", L"Service offline"),
                 fSm, st.pipeReady ? t.success : t.warn);
    }

    // 右：语言图标按钮（点开向上弹出语言列表）
    {
        RectF cb((REAL)L.langX, (REAL)L.langY, (REAL)L.langW, (REAL)L.langH);
        bool open = st.langOpen;
        bool hov = (st.hoverId == CID_ACTION && st.actionHint == ACT_LANG) || open;
        FillRound(g, cb, (REAL)7, open ? t.surfaceHi : (hov ? t.surfaceHi : t.bg));
        StrokeRound(g, cb, (REAL)7, open ? t.accent : (hov ? t.borderHi : t.border), 1.0f);
        DrawIcon(g, RectF(cb.X + (REAL)S(9), cb.Y + (REAL)S(6), (REAL)S(16), (REAL)S(16)),
                 ICON_LANG, open ? t.accent : (hov ? t.text : t.textDim));
    }
}

// ---------------- 语言下拉浮层（最后画，盖在一切之上）----------------
inline void DrawLangPopup(Graphics& g, AppState& st) {
    if (!st.langOpen) return;
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    Layout L = ComputeLayout(st);

    // 弹层宽度 = 整条底部（langX/langW 现在只是右侧小按钮）
    RectF pr((REAL)L.footX, (REAL)L.langPopY, (REAL)L.footW, (REAL)L.langPopH);
    // 阴影感：先画一层稍大的深色圆角
    RectF sh(pr.X - 1, pr.Y + 2, pr.Width + 2, pr.Height + 3);
    FillRound(g, sh, (REAL)9, Color(90, 0, 0, 0));
    FillRound(g, pr, (REAL)8, t.surfaceHi);
    StrokeRound(g, pr, (REAL)8, t.borderHi, 1.0f);

    const wchar_t* names[2] = { L"中文", L"English" };
    Font f = MakeF(S(12));
    for (int i = 0; i < 2; i++) {
        RectF ir(pr.X + (REAL)S(4), pr.Y + (REAL)S(4) + (REAL)(i * L.langItemH),
                 pr.Width - (REAL)S(8), (REAL)L.langItemH);
        bool sel = st.english == (i == 1);
        bool hov = (st.hoverId == CID_LANG_POP && st.hoverIndex == i);
        if (hov) FillRound(g, ir, (REAL)6, t.surface);
        TextLeftVC(g, ir, names[i], f, sel ? t.accent : t.text, (REAL)S(10));
        if (sel) {
            // 右侧勾
            REAL cx = ir.X + ir.Width - (REAL)S(16), cy = ir.Y + ir.Height / 2;
            Pen pen(t.accent, 1.8f);
            pen.SetStartCap(LineCapRound); pen.SetEndCap(LineCapRound);
            g.DrawLine(&pen, cx - (REAL)S(4), cy, cx - (REAL)S(1), cy + (REAL)S(3));
            g.DrawLine(&pen, cx - (REAL)S(1), cy + (REAL)S(3), cx + (REAL)S(5), cy - (REAL)S(4));
        }
    }
}


// ---------------- 顶栏 ----------------
inline void DrawTopBar(Graphics& g, AppState& st) {
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    int navW = S(m.navW);
    int pad = S(m.pad);
    Layout L = ComputeLayout(st);

    Pen sep(t.border, 1.0f);
    g.DrawLine(&sep, navW, S(m.topH) - 1, m.w, S(m.topH) - 1);

    int x = navW + pad;

    const eposdev::DeviceInfo* dev = nullptr;
    if (st.selectedDevice >= 0 && st.selectedDevice < (int)st.devices.size())
        dev = &st.devices[st.selectedDevice];

    // ---- 设备信息已移到侧栏左下角（见 DrawSidebar 底部）----
    // 顶栏只留页面标题：这是通用音频面板，不该被某款耳机占一块位置。


    // ---- 页面标题 ----
    int titleX = x;
    Font fTitle = MakeF(S(16), true);
    const NavDef* nd = NavByPage(st, st.page);
    TextLeft(g, (REAL)titleX, (REAL)S(18), st.T(nd->zh, nd->en), fTitle, t.text);

    // ---- 右上角关闭按钮 ----
    {
        RectF cb = CloseButtonRect();
        bool hov = (st.hoverId == CID_CLOSE);
        if (hov) FillRound(g, cb, (REAL)6, t.surfaceHi);
        REAL ins = (REAL)S(6);
        DrawIcon(g, RectF(cb.X + ins, cb.Y + ins, cb.Width - ins * 2, cb.Height - ins * 2),
                 ICON_CLOSE, hov ? t.text : t.textDim);
    }

    // ---- 右侧电量环（放在关闭按钮左边，避免重叠）----
    if (dev && dev->IsHeadset() && dev->battery >= 0) {
        REAL cx = (REAL)(m.w - S(16) - S(24) - S(10) - S(15)), cy = (REAL)(S(m.topH) / 2);
        REAL r = (REAL)S(15);
        RectF rc(cx - r, cy - r, r * 2, r * 2);
        Pen track(t.border, (REAL)3.5f);
        g.DrawEllipse(&track, rc);
        int pct = dev->battery;
        Color pc = pct <= 20 ? t.danger : (pct <= 40 ? t.warn : t.success);
        Pen prog(pc, (REAL)3.5f);
        prog.SetStartCap(LineCapRound); prog.SetEndCap(LineCapRound);
        g.DrawArc(&prog, rc, -90.0f, 360.0f * pct / 100.0f);
        Font fB = MakeF(S(11), true);
        TextCenter(g, rc, std::to_wstring(pct).c_str(), fB, t.text);
    }
}

// ---------------- 降噪显示（统一口径）----------------
//
// ★ 重要事实（实测）：H3PRO 上服务返回的 noiseReductionLevel 恒为 "0"，
//   且 nrAvailability 恒为空串 —— 空表示"服务不提供该设备的降噪档位信息"。
//   所以不能直接把 0 显示成"关闭"，那会与耳机实际的 ANC 开关矛盾。
//   H3PRO 的 ANC 是耳机上的物理开关，Windows 侧读不到。
//
//   判定：
//     nrStateKnown = true  -> 服务确实给了降噪状态，按档位显示
//     nrStateKnown = false -> 显示"耳机端控制"，不谎报开关状态
inline std::wstring NoiseReductionText(const AppState& st, const eposdev::DeviceInfo* dev) {
    if (!dev) return st.T(L"未连接", L"Not connected");
    if (!dev->IsHeadset()) return st.T(L"耳机离线", L"Headset offline");
    // ★ HID 监听拿到的真实 ANC 状态优先（dongle 按键上报）
    if (st.ancState == 1) return st.T(L"开", L"On");
    if (st.ancState == 0) return st.T(L"关", L"Off");
    if (dev->nrStateKnown && dev->noiseReductionLevel >= 0) {
        if (dev->noiseReductionLevel == 0) return st.T(L"关闭", L"Off");
        int lv = dev->noiseReductionLevel;
        return (lv <= 1) ? st.T(L"开启 · 低", L"On · Low")
             : (lv == 2) ? st.T(L"开启 · 中", L"On · Medium")
                         : st.T(L"开启 · 高", L"On · High");
    }
    // 服务读不到真实状态 —— 如实说明，不谎报
    return st.T(L"耳机端控制", L"Headset-side");
}

// ---------------- 概览页 ----------------
inline void DrawOverview(Graphics& g, AppState& st) {
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    Layout L = ComputeLayout(st);

    const eposdev::DeviceInfo* dev = nullptr;
    if (st.selectedDevice >= 0 && st.selectedDevice < (int)st.devices.size())
        dev = &st.devices[st.selectedDevice];

    // ---- 指标卡 ----
    struct Tile { const wchar_t* label; std::wstring value; Color vc; };
    std::vector<Tile> tiles;
    if (st.eposOnline) {
        tiles.push_back({ st.T(L"电量", L"Battery"),
                          dev && dev->battery >= 0 ? (std::to_wstring(dev->battery) + L"%") : L"—",
                          (dev && dev->battery >= 0 && dev->battery <= 20) ? t.danger : t.text });
        tiles.push_back({ st.T(L"降噪", L"Noise reduction"), NoiseReductionText(st, dev), t.text });
        tiles.push_back({ st.T(L"耳机固件", L"Headset firmware"),
                          dev && dev->IsHeadset() && !dev->firmwareVersion.empty()
                            ? dev->firmwareVersion
                            : (dev && dev->IsDongle() ? st.T(L"耳机离线", L"Offline") : L"—"), t.text });
        tiles.push_back({ st.T(L"播放延迟", L"Playback latency"),
                          dev ? (dev->latencyLevel == 1 ? st.T(L"低延迟", L"Low")
                               : dev->latencyLevel == 2 ? st.T(L"稳定", L"Stable")
                               : dev->latencyLevel >= 0 ? st.T(L"标准", L"Standard")
                               : st.T(L"不支持", L"N/A")) : L"—", t.text });
    } else {
        // 通用模式：统计卡换成所有用户都关心的系统指标
        std::wstring btBatt = L"—";
        int outN = 0, inN = 0;
        std::wstring outFmt = L"—";
        if (st.endpoints) {
            for (const auto& ep : *st.endpoints) {
                outN++;
                if (ep.kind == KIND_BT && ep.batt >= 0)
                    btBatt = std::to_wstring(ep.batt) + L"%";
                if (ep.id == st.currentOutputId && !ep.fmt.empty()) outFmt = ep.fmt;
            }
        }
        if (st.captureEndpoints) inN = (int)st.captureEndpoints->size();
        tiles.push_back({ st.T(L"蓝牙电量", L"BT battery"), btBatt,
                          btBatt != L"—" && btBatt <= L"20%" ? t.danger : t.text });
        tiles.push_back({ st.T(L"播放设备", L"Playback devs"), std::to_wstring(outN), t.text });
        tiles.push_back({ st.T(L"录音设备", L"Recording devs"), std::to_wstring(inN), t.text });
        if (outFmt.size() > 11) outFmt = outFmt.substr(0, 10) + L"…";
        tiles.push_back({ st.T(L"输出格式", L"Output format"), outFmt, t.text });
    }

    Font fTileL = MakeF(S(11));
    Font fTileV = MakeF(S(18), true);
    for (size_t i = 0; i < tiles.size(); i++) {
        RectF r((REAL)(L.contentX + (int)i * (L.ovTileW + S(m.gutter))), (REAL)L.ovTileY,
                (REAL)L.ovTileW, (REAL)L.ovTileH);
        FillRound(g, r, (REAL)10, t.surface);
        StrokeRound(g, r, (REAL)10, t.border, 1.0f);
        TextLeft(g, r.X + (REAL)S(14), r.Y + (REAL)S(12), tiles[i].label, fTileL, t.textDim);
        // 数值可能较长（"开启 · 中"），用小一号字体并允许省略
        TextLeft(g, r.X + (REAL)S(14), r.Y + (REAL)S(32), tiles[i].value.c_str(), fTileV, tiles[i].vc);
    }

    // ---- 音量卡片 ----
    {
        RectF vc((REAL)L.contentX, (REAL)L.volY, (REAL)L.contentW, (REAL)L.volH);
        FillRound(g, vc, (REAL)10, t.surface);
        StrokeRound(g, vc, (REAL)10, t.border, 1.0f);
        Font fVolTitle = MakeF(S(13), true);
        TextLeft(g, vc.X + (REAL)S(14), vc.Y + (REAL)S(12),
                 st.T(L"音量", L"Volume"), fVolTitle, t.text);

        struct VolRow { const wchar_t* zh; const wchar_t* en; int val; bool muted; bool isMic; };
        VolRow vr[2] = {
            { L"扬声器", L"Speakers", st.speakerVol, st.speakerMuted, false },
            { L"麦克风", L"Microphone", st.micVol,   st.micMuted,    true  },
        };
        Font fVolLbl = MakeF(S(12));
        Font fVolVal = MakeF(S(11));
        for (int k = 0; k < 2; k++) {
            int ry = L.volY + S(40) + k * L.volRowH;
            // 标签
            StringFormat sfL; sfL.SetAlignment(StringAlignmentNear); sfL.SetLineAlignment(StringAlignmentCenter);
            SolidBrush bL(t.textDim);
            g.DrawString(st.T(vr[k].zh, vr[k].en), -1, &fVolLbl,
                         RectF((REAL)L.contentX + (REAL)S(14), (REAL)ry,
                               (REAL)(L.volTrackX - L.contentX - S(20)), (REAL)S(30)),
                         &sfL, (Brush*)&bL);

            // 轨道
            RectF tr((REAL)L.volTrackX, (REAL)(ry + S(6)), (REAL)L.volTrackW, (REAL)S(22));
            double pct = vr[k].val >= 0 ? vr[k].val / 100.0 : 0.0;
            wchar_t buf[16];
            if (vr[k].val >= 0) swprintf(buf, 16, L"%d", vr[k].val);
            else wcscpy(buf, L"--");
            Slider(g, tr, pct, fVolVal, buf);

            // 静音按钮：图标按钮（喇叭 / 麦克风，静音时加斜杠并变红）
            RectF mb((REAL)L.volBtnX, (REAL)(ry + S(2)),
                     (REAL)L.volBtnW, (REAL)S(28));
            bool hovM = (st.hoverId == CID_ACTION &&
                         st.actionHint == (k == 0 ? ACT_MUTE_SPK : ACT_MUTE_MIC));
            FillRound(g, mb, (REAL)6, vr[k].muted ? t.dangerSoft : (hovM ? t.surfaceHi : t.surface));
            StrokeRound(g, mb, (REAL)6, vr[k].muted ? t.danger : t.border, 1.0f);
            {
                REAL ins = (REAL)S(7);
                RectF ir(mb.X + ins, mb.Y + (mb.Height - (mb.Width - ins * 2)) / 2,
                         mb.Width - ins * 2, mb.Width - ins * 2);
                Color ic = vr[k].muted ? t.danger : (hovM ? t.text : t.textDim);
                // 麦克风行用麦克风图标，扬声器行用喇叭图标
                if (k == 1) {
                    DrawIcon(g, ir, ICON_MIC, ic);
                } else {
                    DrawIcon(g, ir, ICON_SPEAKER, ic);
                }
                if (vr[k].muted) {
                    // 静音斜杠
                    Pen sl(ic, (REAL)1.6f);
                    sl.SetStartCap(LineCapRound); sl.SetEndCap(LineCapRound);
                    g.DrawLine(&sl, ir.X + ir.Width * 0.08f, ir.Y + ir.Height * 0.92f,
                                     ir.X + ir.Width * 0.92f, ir.Y + ir.Height * 0.08f);
                }
            }
        }
    }

    // ---- 两栏面板 ----
    int colW = (L.contentW - S(m.gutter)) / 2;
    int gap = L.contentW - colW * 2;      // 保证两栏之和等于内容宽

    // 左：已连接设备（面板固定高，设备多时内部滚动）
    OvDevList od = OvDevLayout(st, L);
    {
        // ★ 滚动量在这里夹紧：内容变短时立即回弹到合法范围
        if (st.ovDevScroll > od.maxScroll) st.ovDevScroll = od.maxScroll;
        if (st.ovDevScroll < 0) st.ovDevScroll = 0;
    }
    RectF pl = od.panel;
    FillRound(g, pl, (REAL)10, t.surface);
    StrokeRound(g, pl, (REAL)10, t.border, 1.0f);
    Font fPanel = MakeF(S(13), true);
    TextLeft(g, pl.X + (REAL)S(14), pl.Y + (REAL)S(14),
             st.T(L"已连接设备", L"Connected devices"), fPanel, t.text);

    Font fDev = MakeF(S(13), true);
    Font fDevS = MakeF(S(11));
    {
        // 内部滚动：裁剪到可视区，绘制 y 统一减去滚动量
        g.SetClip(od.view);
        int iy = (int)od.view.Y - (int)st.ovDevScroll;
        if (od.hasHeadset) {
            const eposdev::DeviceInfo& dv = st.devices[st.selectedDevice];
            RectF dr((REAL)(pl.X + S(10)), (REAL)iy, (REAL)(pl.Width - S(20)), (REAL)S(48));
            FillRound(g, dr, (REAL)8, t.surfaceHi);
            RectF av(dr.X + (REAL)S(10), dr.Y + (REAL)S(11), (REAL)S(26), (REAL)S(26));
            FillRound(g, av, (REAL)13, t.accent);
            DrawIcon(g, RectF(av.X + av.Width * 0.26f, av.Y + av.Height * 0.26f,
                              av.Width * 0.48f, av.Height * 0.48f),
                     ICON_HEADSET, Color(255, 255, 255, 255));
            TextLeft(g, dr.X + (REAL)S(46), dr.Y + (REAL)S(8),
                     dv.deviceDisplayName.c_str(), fDev, t.text);
            std::wstring sub = LinkShort(st, dv);
            if (dv.battery >= 0) sub += L" · " + std::to_wstring(dv.battery) + L"%";
            TextLeft(g, dr.X + (REAL)S(46), dr.Y + (REAL)S(26), sub.c_str(), fDevS, t.textDim);
            iy += S(52);
        }
        if (st.endpoints) {
            for (const auto& ep : *st.endpoints) {
                if (ep.kind == KIND_EPOS || ep.kind == KIND_EXCLUDED) continue;
                RectF dr((REAL)(pl.X + S(10)), (REAL)iy, (REAL)(pl.Width - S(20)), (REAL)S(42));
                bool cur = (ep.id == st.currentOutputId);
                if (cur) FillRound(g, dr, (REAL)8, t.accentSoft);
                RectF av(dr.X + (REAL)S(10), dr.Y + (REAL)S(8), (REAL)S(26), (REAL)S(26));
                FillRound(g, av, (REAL)13, cur ? t.accent : t.surfaceHi);
                IconId eic = ICON_MUSIC;
                if (ep.kind == KIND_BT)           eic = ICON_BT;
                else if (ep.kind == KIND_REALTEK) eic = ICON_CHIP;
                else if (ep.kind == KIND_VIRTUAL) eic = ICON_SLIDERS;
                DrawIcon(g, RectF(av.X + av.Width * 0.28f, av.Y + av.Height * 0.28f,
                                  av.Width * 0.44f, av.Height * 0.44f),
                         eic, cur ? Color(255,255,255,255) : t.textDim);
                std::wstring n2 = ep.name;
                if (n2.size() > 22) n2 = n2.substr(0, 21) + L"…";
                TextLeft(g, dr.X + (REAL)S(46), dr.Y + (REAL)S(5), n2.c_str(), fDev, t.text);
                std::wstring sub2 = cur ? st.T(L"当前默认输出", L"Current output") : L"";
                if (ep.kind == KIND_BT && ep.batt >= 0)
                    sub2 += (sub2.empty() ? L"" : L"  ·  ") + std::to_wstring(ep.batt) + L"%";
                TextLeft(g, dr.X + (REAL)S(46), dr.Y + (REAL)S(22),
                         sub2.c_str(), fDevS, t.accent);
                iy += S(46);
            }
        }
        g.ResetClip();

        // 可滚动时画一条细滚动条（面板右缘）
        if (od.maxScroll > 0) {
            REAL trackH = od.view.Height - (REAL)S(8);
            REAL th = trackH * (od.view.Height / od.content);
            if (th < (REAL)S(24)) th = (REAL)S(24);
            REAL ty = od.view.Y + (REAL)S(4) +
                      (trackH - th) * (st.ovDevScroll / od.maxScroll);
            RectF track(od.view.X + od.view.Width - (REAL)S(5),
                        od.view.Y + (REAL)S(4), (REAL)S(3), trackH);
            FillRound(g, track, (REAL)1.5f, t.border);
            FillRound(g, RectF(track.X, ty, (REAL)S(3), th), (REAL)1.5f, t.textFaint);
        }
    }

    // 右：设备状态（EPOS 在线 → 耳机状态；否则 → 系统默认设备）
    RectF pr((REAL)(L.contentX + colW + gap), (REAL)L.ovPanelY, (REAL)colW, (REAL)L.ovPanelH);
    FillRound(g, pr, (REAL)10, t.surface);
    StrokeRound(g, pr, (REAL)10, t.border, 1.0f);
    TextLeft(g, pr.X + (REAL)S(14), pr.Y + (REAL)S(14),
             st.eposOnline ? st.T(L"耳机状态", L"Headset status")
                           : st.T(L"系统默认设备", L"System defaults"), fPanel, t.text);

    struct Row { const wchar_t* label; std::wstring value; };
    std::vector<Row> rows;
    if (st.eposOnline && dev && dev->IsHeadset()) {
        // ★ ANC：dongle HID 会上报按键状态（只读监听），未按键前显示"待同步"
        std::wstring anc;
        if (st.ancState == 1)      anc = st.T(L"开（耳机端）", L"On (headset)");
        else if (st.ancState == 0) anc = st.T(L"关（耳机端）", L"Off (headset)");
        else                       anc = st.T(L"按一下耳机 ANC 键即可同步",
                                              L"Press the ANC key once to sync");
        rows.push_back({ st.T(L"降噪", L"Noise reduction"), anc });
        rows.push_back({ st.T(L"侧音", L"Sidetone"),
                         dev->sideToneGain >= 0 ? std::to_wstring(dev->sideToneGain) : L"—" });
        // 有线 + dongle 同时插着时，服务端固定走 dongle 链路（音频/控制都走 2.4G），
        // 有线那条只是历史存档（电量/参数不刷新）。把"USB 线已接"标出来，
        // 否则用户插着线看到"2.4 GHz"会以为状态不对。
        bool cable = false;
        for (const auto& d : st.devices)
            if (d.IsHeadset() && LinkIsWired(d)) { cable = true; break; }
        std::wstring conn = LinkLong(st, *dev);
        if (cable && LinkIsDongle(*dev))
            conn += st.T(L" · USB 线已接", L" · USB cable");
        rows.push_back({ st.T(L"连接方式", L"Connection"), conn });
        rows.push_back({ st.T(L"固件", L"Firmware"),
                         dev->firmwareVersion.empty() ? L"—" : dev->firmwareVersion });
    } else if (st.eposOnline && dev && dev->IsDongle()) {
        rows.push_back({ st.T(L"降噪", L"Noise reduction"), st.T(L"耳机离线", L"Headset offline") });
        rows.push_back({ st.T(L"接收器固件", L"Dongle firmware"),
                         dev->firmwareVersion.empty() ? L"—" : dev->firmwareVersion });
    } else {
        // 通用模式：列出系统默认输出 / 输入 —— 这是所有用户都关心的
        std::wstring outName = L"—", inName = L"—";
        if (st.endpoints)
            for (const auto& ep : *st.endpoints)
                if (ep.id == st.currentOutputId) { outName = ep.name; break; }
        if (st.captureEndpoints)
            for (const auto& ep : *st.captureEndpoints)
                if (ep.id == st.currentInputId) { inName = ep.name; break; }
        if (outName.size() > 34) outName = outName.substr(0, 33) + L"…";
        if (inName.size() > 34)  inName  = inName.substr(0, 33) + L"…";
        rows.push_back({ st.T(L"模式", L"Mode"),
                         st.T(L"通用音频控制", L"Generic audio control") });
        rows.push_back({ st.T(L"默认输出", L"Default output"), outName });
        rows.push_back({ st.T(L"默认输入", L"Default input"), inName });
        rows.push_back({ st.T(L"提示", L"Tip"),
                         st.T(L"连接 EPOS 耳机后解锁 EQ / 效果控制",
                              L"Connect an EPOS headset for EQ / effects") });
    }
    Font fRowL = MakeF(S(12));
    Font fRowV = MakeF(S(12), true);
    int ry = (int)pr.Y + S(44);
    for (size_t i = 0; i < rows.size(); i++) {
        KeyValueRow(g, pr.X + (REAL)S(10), (REAL)ry, (REAL)(colW - S(20)), (REAL)S(28),
                    rows[i].label, rows[i].value, fRowL, fRowV, (i % 2) == 0);
        ry += S(28);
    }
    // 降噪的"状态来源 + 最后同步时间"：让用户能判断这是实时值还是旧值
    if (st.eposOnline && dev && dev->IsHeadset()) {
        std::wstring note;
        if (st.ancAt == 0) {
            note = st.T(L"按一下耳机 ANC 键即可同步", L"Press the headset ANC key to sync");
        } else if (st.ancAt == 1) {
            // 1 是哨兵：状态来自 settings.ini（上次运行拨过），不是本次实时同步
            note = st.T(L"降噪状态：上次已知，拨动滑块即刷新",
                        L"ANC state: last known — toggle the slider to refresh");
        } else {
            DWORD age = (GetTickCount() - st.ancAt) / 1000;
            if (age < 5) note = st.T(L"降噪状态：刚刚同步", L"ANC state: synced just now");
            else if (age < 60) note = st.T(L"降噪状态：%d 秒前同步", L"ANC state: synced %ds ago");
            else note = st.T(L"降噪状态：%d 分钟前同步", L"ANC state: synced %dm ago");
            if (age >= 5 && age < 60) {
                wchar_t b[96];
                swprintf(b, 96, note.c_str(), (int)age);
                note = b;
            } else if (age >= 60) {
                wchar_t b[96];
                swprintf(b, 96, note.c_str(), (int)(age / 60));
                note = b;
            }
        }
        TextLeft(g, pr.X + (REAL)S(12), (REAL)(ry + S(2)), note.c_str(), MakeF(S(10)), t.textFaint);
    }

    st.contentHeight = (float)(L.ovPanelY + L.ovPanelH - L.contentTop + S(24));
}

// ---------------- 声音页 ----------------
inline void DrawSound(Graphics& g, AppState& st) {
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    Layout L = ComputeLayout(st);
    const bool genericSound = !st.eposOnline;

    // ---- 通用输出模式：顶部说明当前 EQ 通过 Equalizer APO 作用于哪个设备 ----
    if (genericSound) {
        // ★ 只有"开关开着 + 当前默认输出端点真的挂了 EAPO"才算已生效。
        //   只勾了 Realtek 时，蓝牙耳机等没在 Device Selector 勾选的端点不会加载 APO DLL，
        //   以前这里照样显示"已生效/作用于蓝牙"，是假的。
        const bool hooked = st.apoHooked;
        const bool active = st.setApoEq && hooked;
        RectF b((REAL)L.contentX, (REAL)L.apoBannerY, (REAL)L.contentW, (REAL)L.apoBannerH);
        FillRound(g, b, (REAL)10, t.surface);
        StrokeRound(g, b, (REAL)10, active ? t.accent : t.warn, 1.0f);
        RectF bar(b.X + (REAL)S(14), b.Y + (REAL)S(12), (REAL)S(3), b.Height - (REAL)S(24));
        FillRound(g, bar, (REAL)S(1.5f), active ? t.accent : t.warn);
        TextLeft(g, b.X + (REAL)S(28), b.Y + (REAL)S(10),
                 st.T(L"通用输出 EQ · Equalizer APO", L"Generic output EQ · Equalizer APO"),
                 MakeF(S(12), true), t.text);
        std::wstring outName;
        if (st.endpoints) {
            for (const auto& ep : *st.endpoints)
                if (ep.id == st.currentOutputId) { outName = ep.name; break; }
        }
        const wchar_t* outLabel = outName.empty() ? st.T(L"当前输出", L"current output") : outName.c_str();
        wchar_t line[512];
        if (st.setApoEq && hooked) {
            swprintf(line, 512,
                     st.T(L"当前作用于 %ls · 该输出的独立曲线，所有应用生效，改预设 / 拖曲线即时写入",
                          L"Active on %ls · this output's own curve, system-wide, edits apply live"),
                     outLabel);
        } else if (st.setApoEq) {
            swprintf(line, 512,
                     st.T(L"未生效：%ls 未在 Equalizer APO 中启用 · 点此前往均衡器页，打开 Device Selector 勾选并重启",
                          L"Not applied: %ls is not enabled in Equalizer APO · click for the Equalizer page → Open Device Selector, tick it and reboot"),
                     outLabel);
        } else {
            wcscpy(line, st.T(L"未开启：点此前往均衡器页，启用通用输出 EQ",
                              L"Off: click to open the Equalizer page and enable generic EQ"));
        }
        {
            StringFormat sf; sf.SetAlignment(StringAlignmentNear); sf.SetLineAlignment(StringAlignmentCenter);
            sf.SetTrimming(StringTrimmingEllipsisCharacter); sf.SetFormatFlags(StringFormatFlagsNoWrap);
            Color lc = active ? t.textDim : t.warn;
            SolidBrush br(lc);
            Font fLine = MakeF(S(11));
            g.DrawString(line, -1, &fLine,
                         RectF(b.X + (REAL)S(28), b.Y + (REAL)S(30), b.Width - (REAL)S(112), (REAL)S(24)),
                         &sf, &br);
        }
        RectF pill(b.X + b.Width - (REAL)S(90), b.Y + (REAL)S(19), (REAL)S(74), (REAL)S(26));
        FillRound(g, pill, (REAL)S(13), active ? t.accentSoft : Color(255, 0x3A, 0x2C, 0x1E));
        const wchar_t* pillTxt = active ? st.T(L"已生效", L"Active")
                               : (st.setApoEq ? st.T(L"未挂载", L"Not hooked")
                                              : st.T(L"未开启", L"Off"));
        TextCenter(g, pill, pillTxt, MakeF(S(11), true), active ? t.accent : t.warn);
    }

    Font fSec = MakeF(S(13), true);
    Font fCard = MakeF(S(13), true);
    Font fCardS = MakeF(S(11));
    Font fVal = MakeF(S(11));

    const eposdev::DeviceInfo* dev = nullptr;
    if (st.selectedDevice >= 0 && st.selectedDevice < (int)st.devices.size())
        dev = &st.devices[st.selectedDevice];

    // ---- 预设 ----
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.presetGridY - L.titleH + S(4)),
                 st.T(L"预设", L"Presets"), fSec);

    for (int i = 0; i < PresetCount(st); i++) {
        int r = i / L.presetCols, c = i % L.presetCols;
        RectF cr((REAL)(L.contentX + c * (L.presetCardW + S(m.gutter))),
                 (REAL)(L.presetGridY + r * (L.presetCardH + S(m.gutter))),
                 (REAL)L.presetCardW, (REAL)L.presetCardH);
        bool sel = (i == st.currentPreset);
        // ★ 命中返回的是 CID_PRESET_BASE + hoverIndex（不带序号的 id），
        //   这里必须用 hoverIndex 判断，否则永远只高亮第 0 张卡。
        bool hov = (st.hoverId == CID_PRESET_BASE && st.hoverIndex == i);
        Card(g, cr, hov && !sel, sel);
        const eposfx::Preset& p = st.presets[i];
        TextLeft(g, cr.X + (REAL)S(12), cr.Y + (REAL)S(9),
                 st.english ? p.en.c_str() : p.zh.c_str(), fCard, sel ? t.accent : t.text);
        TextLeft(g, cr.X + (REAL)S(12), cr.Y + (REAL)S(28),
                 sel ? st.T(L"当前使用", L"In use")
                     : (p.builtin ? st.T(L"出厂预设", L"Factory") : st.T(L"自定义", L"Custom")),
                 fCardS, sel ? t.accent : t.textFaint);
        // 迷你曲线
        {
            REAL mx = cr.X + (REAL)S(12), my = cr.Y + (REAL)S(50);
            REAL mw = cr.Width - (REAL)S(24), mh = (REAL)S(10);
            Pen mp(t.borderHi, (REAL)1.4f);
            g.DrawLine(&mp, mx, my, mx + mw, my);
            REAL px = mx, py = my;
            for (int b = 0; b < 9; b++) {
                REAL nx = mx + mw * (b + 1) / 9.0f;
                REAL ny = my - (REAL)(p.speakerEq[b] / 6.0 * mh / 2.0);
                Pen sp(sel ? t.accent : t.textFaint, (REAL)1.4f);
                g.DrawLine(&sp, px, py, nx, ny);
                px = nx; py = ny;
            }
        }
        // 自定义预设：右上角 ×（点了删除）
        if (!p.builtin) {
            RectF xx(cr.X + cr.Width - (REAL)S(22), cr.Y + (REAL)S(4),
                     (REAL)S(18), (REAL)S(18));
            bool xhov = (st.hoverId == CID_PRESET_DEL && st.hoverIndex == i);
            if (xhov) FillRound(g, xx, (REAL)5, t.surfaceHi);
            DrawIcon(g, RectF(xx.X + (REAL)S(2), xx.Y + (REAL)S(2),
                              (REAL)S(14), (REAL)S(14)),
                     ICON_CLOSE, xhov ? t.danger : t.textFaint);
        }
    }

    // ---- 扬声器 EQ ----
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.eqY - L.titleH + S(4)),
                 st.T(L"扬声器均衡器", L"Speaker equalizer"), fSec);
    {
        std::wstring eqSub;
        if (!genericSound) {
            eqSub = st.T(L"EPOS 耳机独立曲线", L"EPOS headset curve");
        } else {
            std::wstring outN;
            if (st.endpoints)
                for (const auto& ep : *st.endpoints)
                    if (ep.id == st.currentOutputId) { outN = ep.name; break; }
            eqSub = outN.empty()
                  ? st.T(L"当前输出独立曲线", L"Per-device curve")
                  : (std::wstring(st.T(L"独立曲线 · 仅作用于 ", L"Per-device curve · ")) + outN);
        }
        StringFormat sfR; sfR.SetAlignment(StringAlignmentFar); sfR.SetLineAlignment(StringAlignmentCenter);
        sfR.SetTrimming(StringTrimmingEllipsisCharacter); sfR.SetFormatFlags(StringFormatFlagsNoWrap);
        SolidBrush brR(t.textFaint);
        Font fR = MakeF(S(10));
        g.DrawString(eqSub.c_str(), -1, &fR,
                     RectF((REAL)L.contentX + (REAL)S(120), (REAL)(L.eqY - L.titleH),
                           (REAL)L.contentW - (REAL)S(120), (REAL)L.titleH),
                     &sfR, &brR);
    }

    RectF eq((REAL)L.contentX, (REAL)L.eqY, (REAL)L.contentW, (REAL)L.eqH);
    FillRound(g, eq, (REAL)10, t.surface);
    StrokeRound(g, eq, (REAL)10, t.border, 1.0f);

    REAL plotX = eq.X + (REAL)S(40);
    REAL plotW = eq.Width - (REAL)S(56);
    REAL top = eq.Y + (REAL)S(22);
    REAL h = eq.Height - (REAL)S(56);
    REAL mid = top + h / 2;

    Pen ml(t.border, 1.0f);
    g.DrawLine(&ml, plotX, mid, plotX + plotW, mid);
    Font fTick = MakeF(S(9));
    StringFormat sfTick; sfTick.SetAlignment(StringAlignmentFar); sfTick.SetLineAlignment(StringAlignmentCenter);
    SolidBrush brt(t.textFaint);
    g.DrawString(L"+6", -1, &fTick, RectF(eq.X + (REAL)S(8), top - (REAL)S(8), (REAL)S(24), (REAL)16), &sfTick, &brt);
    g.DrawString(L"0",  -1, &fTick, RectF(eq.X + (REAL)S(8), mid - (REAL)S(8), (REAL)S(24), (REAL)16), &sfTick, &brt);
    g.DrawString(L"-6", -1, &fTick, RectF(eq.X + (REAL)S(8), top + h - (REAL)S(8), (REAL)S(24), (REAL)16), &sfTick, &brt);

    REAL bandW = plotW / 9.0f;
    REAL prevX = 0, prevY = 0;
    for (int b = 0; b < 9; b++) {
        REAL cx = plotX + bandW * (b + 0.5f);
        REAL cy = mid - (REAL)(st.sound.speakerEq[b] / 6.0 * (h / 2));
        if (b > 0) { Pen sp(t.accent, (REAL)2); g.DrawLine(&sp, prevX, prevY, cx, cy); }
        prevX = cx; prevY = cy;
    }
    for (int b = 0; b < 9; b++) {
        REAL cx = plotX + bandW * (b + 0.5f);
        REAL cy = mid - (REAL)(st.sound.speakerEq[b] / 6.0 * (h / 2));
        bool act = (st.hoverId == CID_EQ_BASE && st.hoverIndex == b && st.scroll.dragging);
        Dot(g, cx, cy, (REAL)S(4.5), act ? Color(255,255,255,255) : t.accent);
        static const wchar_t* kF[9] = { L"32", L"64", L"125", L"250", L"500", L"1K", L"2K", L"4K", L"8K" };
        StringFormat cf; cf.SetAlignment(StringAlignmentCenter);
        g.DrawString(kF[b], -1, &fTick,
                     RectF(cx - bandW / 2, top + h + (REAL)S(10), bandW, (REAL)16), &cf, &brt);
    }

    // ---- 效果 / 数值：EPOS 耳机专属，通用输出模式（EPOS 离线）整段隐藏 ----
    if (!genericSound) {
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.segY - L.titleH + S(4)),
                 st.T(L"效果", L"Effects"), fSec);

    struct SegDef { SegKind kind; const wchar_t* zh; const wchar_t* en;
                    const wchar_t* hzh; const wchar_t* hen;
                    std::vector<std::wstring> opts; int selected; bool enabled = true; };
    std::vector<SegDef> segs;
    segs.push_back({ SEG_SURROUND, L"3D 声场", L"3D surround",
                     L"模拟环绕包围感，看片更沉浸；听音乐可能变糊",
                     L"Simulated surround for movies; can smear music",
                     { st.T(L"关",L"Off"), st.T(L"开",L"On") }, st.sound.surround3D ? 1 : 0 });
    // ★ 语音增强只有开/关两态（对应设备字段 micEqEnabled）。
    //   以前做成了 关/暖/清晰 三档，但底层只存 bool，选"暖"界面永远显示"清晰"。
    segs.push_back({ SEG_VOICE, L"语音增强", L"Voice enhance",
                     L"启用麦克风侧的语音增强（与麦克风 EQ 配合）",
                     L"Turns on mic-side voice enhancement (works with the mic EQ)",
                     { st.T(L"关",L"Off"), st.T(L"开",L"On") }, st.sound.voiceEnhance ? 1 : 0 });
    segs.push_back({ SEG_DIRECT, L"直达声", L"Direct sound",
                     L"跳过部分音效处理，声音更直接、更少延迟",
                     L"Bypasses extra processing: more direct, lower latency",
                     { st.T(L"关",L"Off"), st.T(L"开",L"On") }, st.sound.directSound ? 1 : 0 });
    {
        // 降噪档位：来自设备的 noiseReductionLevel（0=关，1/2/3=低中高）
        // H3PRO 上服务读不到真实档位（nrAvailability 为空）→ 分段控件置灰，
        // 并且**不选中任何一项**（选中"关"会误导用户以为降噪是关的）。
        int nrSel = -1;
        bool nrKnown = false;
        if (dev && dev->IsHeadset()) {
            nrKnown = dev->nrStateKnown;
            if (nrKnown && dev->noiseReductionLevel >= 0) {
                nrSel = (dev->noiseReductionLevel == 0) ? 0
                     : (dev->noiseReductionLevel <= 1) ? 1
                     : (dev->noiseReductionLevel == 2) ? 2 : 3;
            }
        }
        segs.push_back({ SEG_NR, L"降噪", L"Noise reduction",
                         L"抵消环境低频噪声（发动机、空调）；H3PRO 由耳机上的开关控制",
                         L"Cancels low-frequency noise; on H3PRO it is a physical switch",
                         { st.T(L"关",L"Off"), st.T(L"低",L"Low"), st.T(L"中",L"Mid"), st.T(L"高",L"High") }, nrSel, nrKnown });
    }

    Font fSeg = MakeF(S(11));
    Font fSegLbl = MakeF(S(12));
    int segBoxH = S(26);
    for (size_t k = 0; k < segs.size(); k++) {
        SegDef& sd = segs[k];
        int rowTop = L.segY + (int)k * L.segRowH;
        // 分段控件（右对齐）
        RectF sr((REAL)(L.contentX + L.contentW - L.segW), (REAL)rowTop,
                 (REAL)L.segW, (REAL)segBoxH);
        std::vector<SegItem> items;
        for (auto& o : sd.opts) items.push_back({ o, sd.enabled });
        DrawSeg(g, sr, items, sd.selected, fSeg);

        // 标签：与分段控件垂直居中对齐
        Font fLbl = MakeF(S(12));
        StringFormat sfL; sfL.SetAlignment(StringAlignmentNear); sfL.SetLineAlignment(StringAlignmentCenter);
        SolidBrush bL(t.textDim);
        g.DrawString(st.T(sd.zh, sd.en), -1, &fLbl,
                     RectF((REAL)L.contentX, (REAL)rowTop, (REAL)L.labelW, (REAL)segBoxH),
                     &sfL, (Brush*)&bL);

        // 不可控时给出说明（放在标签右边，避免与分段控件重叠）
        if (!sd.enabled) {
            StringFormat sfN; sfN.SetAlignment(StringAlignmentNear); sfN.SetLineAlignment(StringAlignmentCenter);
            SolidBrush bN(t.textFaint);
            Font fN = MakeF(S(10));
            g.DrawString(st.T(L"耳机上开关", L"On the headset"), -1, &fN,
                         RectF((REAL)(L.contentX + L.labelW), (REAL)rowTop,
                               (REAL)(L.contentW - L.labelW - L.segW), (REAL)segBoxH),
                         &sfN, (Brush*)&bN);
        }

        // hint：控件下方一行灰字，解释这个开关到底在干什么
        {
            Font fHint = MakeF(S(10));
            StringFormat sfH; sfH.SetAlignment(StringAlignmentNear); sfH.SetLineAlignment(StringAlignmentNear);
            sfH.SetTrimming(StringTrimmingEllipsisCharacter);
            sfH.SetFormatFlags(StringFormatFlagsNoWrap);
            SolidBrush bH(t.textFaint);
            g.DrawString(st.T(sd.hzh, sd.hen), -1, &fHint,
                         RectF((REAL)L.contentX, (REAL)(rowTop + segBoxH + S(4)),
                               (REAL)(L.contentW - S(4)), (REAL)S(16)), &sfH, (Brush*)&bH);
        }
    }

    // ---- 数值 ----
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.sldY - L.titleH + S(4)),
                 st.T(L"数值", L"Levels"), fSec);

    struct SldDef { const wchar_t* zh; const wchar_t* en; const wchar_t* hzh; const wchar_t* hen;
                    double val; double max; };
    double stGain = (dev && dev->sideToneGain >= 0) ? (double)dev->sideToneGain
                                                     : st.sound.sideToneLevel;
    std::vector<SldDef> slds = {
        { L"混响",   L"Reverb",
          L"给声音加一点空间残响；建议 0–20，再大就像在浴室里",
          L"Adds room reverb; keep it 0–20",
          st.sound.reverb,       100 },
        { L"噪声门", L"Noise gate",
          L"麦克风低于阈值的音量直接静音，挡键盘声/呼吸声；设太高会吃掉说话开头",
          L"Silences quiet mic input (keyboard, breathing); too high cuts speech",
          st.sound.noiseGate,    100 },
        { L"侧音",   L"Sidetone",
          L"把你自己的声音回放到耳机里，戴耳机说话才不别扭；0 = 关",
          L"Hear your own voice in the headset; 0 = off",
          stGain,                 20 },
    };
    Font fSldLbl = MakeF(S(12));
    for (size_t k = 0; k < slds.size(); k++) {
        SldDef& sd = slds[k];
        int rowTop = L.sldY + (int)k * L.sldRowH;
        // 标签与轨道垂直居中对齐
        StringFormat sfL; sfL.SetAlignment(StringAlignmentNear); sfL.SetLineAlignment(StringAlignmentCenter);
        SolidBrush bL(t.textDim);
        Font fL2 = MakeF(S(12));
        g.DrawString(st.T(sd.zh, sd.en), -1, &fL2,
                     RectF((REAL)L.contentX, (REAL)rowTop, (REAL)L.labelW, (REAL)S(22)),
                     &sfL, (Brush*)&bL);
        REAL tx = (REAL)L.trackX;
        REAL tw = (REAL)L.trackW;
        RectF tr(tx, (REAL)(rowTop + S(3)), tw, (REAL)S(22));
        wchar_t buf[32];
        swprintf(buf, 32, L"%d", (int)sd.val);
        Slider(g, tr, sd.max > 0 ? sd.val / sd.max : 0, fVal, buf);
        // hint
        {
            Font fHint = MakeF(S(10));
            StringFormat sfH; sfH.SetAlignment(StringAlignmentNear); sfH.SetLineAlignment(StringAlignmentNear);
            sfH.SetTrimming(StringTrimmingEllipsisCharacter);
            sfH.SetFormatFlags(StringFormatFlagsNoWrap);
            SolidBrush bH(t.textFaint);
            g.DrawString(st.T(sd.hzh, sd.hen), -1, &fHint,
                         RectF((REAL)L.contentX, (REAL)(rowTop + S(26)),
                               (REAL)(L.contentW - S(4)), (REAL)S(16)), &sfH, (Brush*)&bH);
        }
    }


    }   // end !genericSound（效果 + 数值）

    // ---- 底部按钮 ----
    struct Btn { const wchar_t* zh; const wchar_t* en; int action; };
    std::vector<Btn> btns;
    if (genericSound) {
        btns = {
            { L"保存为预设", L"Save as preset",   ACT_SAVE },
            { L"清除均衡",   L"Reset EQ to flat", ACT_CLEAR_EQ },
            { L"验证 EQ 生效", L"Verify EQ",       ACT_EQ_TEST },
        };
    } else {
        btns = {
            { L"从官方捕获", L"Capture from app", ACT_CAPTURE },
            { L"保存为预设", L"Save as preset",   ACT_SAVE },
        };
    }
    const int nBtn = (int)btns.size();
    const int gapB = S(10);
    const int bwB = (L.contentW - gapB * (nBtn - 1)) / nBtn;
    for (size_t k = 0; k < btns.size(); k++) {
        REAL bx = (REAL)(L.contentX + (int)k * (bwB + gapB));
        RectF br(bx, (REAL)L.btnY, (REAL)bwB, (REAL)S(m.btnH));
        bool hov = (st.hoverId == CID_ACTION && st.actionHint == btns[k].action);
        FillRound(g, br, (REAL)8, hov ? t.surfaceHi : t.surface);
        StrokeRound(g, br, (REAL)8, t.border, 1.0f);
        TextCenter(g, br, st.T(btns[k].zh, btns[k].en), MakeF(S(12)), hov ? t.text : t.textDim);
    }

    st.contentHeight = (float)(L.btnY + S(m.btnH) - L.contentTop + S(24));
}

// ---------------- 麦克风页 ----------------
inline void DrawMic(Graphics& g, AppState& st) {
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    Layout L = ComputeLayout(st);

    Font fSec = MakeF(S(13), true);

    const eposdev::DeviceInfo* dev = nullptr;
    if (st.selectedDevice >= 0 && st.selectedDevice < (int)st.devices.size())
        dev = &st.devices[st.selectedDevice];

    // ================= 麦克风均衡器 =================
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.micPresetY - L.titleH + S(4)),
                 st.T(L"麦克风均衡器", L"Microphone equalizer"), fSec);

    // ---- 预设 chips ----
    {
        const int n = MicPresetCount();
        const MicPreset* ps = MicPresets();
        int cw = (L.contentW - S(8) * (n - 1)) / n;
        Font fChip = MakeF(S(11));
        for (int i = 0; i < n; i++) {
            RectF cr((REAL)(L.contentX + i * (cw + S(8))), (REAL)L.micPresetY,
                     (REAL)cw, (REAL)L.micPresetH);
            bool sel = (st.micPresetIdx == i);
            bool hov = (st.hoverId == CID_ACTION && st.actionHint == ACT_MIC_PRESET &&
                        st.hoverIndex == i);
            FillRound(g, cr, (REAL)6, sel ? t.accentSoft : (hov ? t.surfaceHi : t.surface));
            StrokeRound(g, cr, (REAL)6, sel ? t.accent : t.border, sel ? 1.4f : 1.0f);
            TextCenter(g, cr, st.T(ps[i].zh, ps[i].en), fChip, sel ? t.text : t.textDim);
        }
    }

    // ---- EQ 曲线 ----
    RectF eq((REAL)L.contentX, (REAL)L.micEqY, (REAL)L.contentW, (REAL)L.micEqH);
    FillRound(g, eq, (REAL)10, t.surface);
    StrokeRound(g, eq, (REAL)10, t.border, 1.0f);

    REAL plotX = eq.X + (REAL)S(40);
    REAL plotW = eq.Width - (REAL)S(56);
    REAL top = eq.Y + (REAL)S(20);
    REAL h = eq.Height - (REAL)S(52);
    REAL mid = top + h / 2;
    Pen ml(t.border, 1.0f);
    g.DrawLine(&ml, plotX, mid, plotX + plotW, mid);

    REAL bandW = plotW / 9.0f;
    REAL prevX = 0, prevY = 0;
    for (int b = 0; b < 9; b++) {
        REAL cx = plotX + bandW * (b + 0.5f);
        REAL cy = mid - (REAL)(st.sound.micEq[b] / 6.0 * (h / 2));
        if (b > 0) { Pen sp(t.purple, (REAL)2); g.DrawLine(&sp, prevX, prevY, cx, cy); }
        prevX = cx; prevY = cy;
    }
    for (int b = 0; b < 9; b++) {
        REAL cx = plotX + bandW * (b + 0.5f);
        REAL cy = mid - (REAL)(st.sound.micEq[b] / 6.0 * (h / 2));
        Dot(g, cx, cy, (REAL)S(4), t.purple);
    }

    // ================= 输入测试（实时电平）=================
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.micTestY - L.titleH + S(4)),
                 st.T(L"输入测试", L"Input test"), fSec);

    {
        RectF card((REAL)L.contentX, (REAL)L.micTestY, (REAL)L.contentW, (REAL)L.micTestH);
        FillRound(g, card, (REAL)10, t.surface);
        StrokeRound(g, card, (REAL)10, t.border, 1.0f);

        const bool on = st.micTestOn;

        // ---- 标题 + 开关按钮 ----
        TextLeft(g, card.X + (REAL)S(14), card.Y + (REAL)S(14),
                 st.T(L"实时电平", L"Live level"), MakeF(S(12)), t.textDim);

        {
            RectF br((REAL)L.micTestBtnX, (REAL)L.micTestBtnY,
                     (REAL)L.micTestBtnW, (REAL)L.micTestBtnH);
            bool hov = (st.hoverId == CID_MIC_TEST);
            if (on) {
                FillRound(g, br, (REAL)7, t.dangerSoft);
                StrokeRound(g, br, (REAL)7, t.danger, 1.0f);
                TextCenter(g, br, st.T(L"停止测试", L"Stop test"), MakeF(S(11), true), t.danger);
            } else {
                FillRound(g, br, (REAL)7, hov ? t.surfaceHi : t.bg);
                StrokeRound(g, br, (REAL)7, hov ? t.borderHi : t.border, 1.0f);
                TextCenter(g, br, st.T(L"开始测试", L"Start test"), MakeF(S(11)), t.text);
            }
        }

        // ---- 电平条 ----
        int barX = card.X + S(14);
        int barW = L.contentW - S(28) - S(64);
        int barY = L.micTestY + S(46);
        int barH = S(12);
        FillRound(g, RectF((REAL)barX, (REAL)barY, (REAL)barW, (REAL)barH),
                  (REAL)6, t.bg);

        auto dbToPx = [&](float db) {
            if (db < -60.0f) db = -60.0f;
            if (db > 0.0f) db = 0.0f;
            return (int)((db + 60.0f) / 60.0f * barW);
        };
        if (on) {
            int fillW = dbToPx(st.micPeakDb);
            if (fillW > 2) {
                // 超过 -9dB 转黄，-2dB 转红，提示可能爆音
                Color c = (st.micPeakDb > -2.0f) ? t.danger
                        : (st.micPeakDb > -9.0f) ? t.warn : t.success;
                FillRound(g, RectF((REAL)barX, (REAL)barY, (REAL)fillW, (REAL)barH),
                          (REAL)6, c);
            }
            // 峰值保持标记
            int holdX = dbToPx(st.micPeakHoldDb);
            if (st.micPeakHoldDb > -60.0f) {
                SolidBrush hb(t.textDim);
                g.FillRectangle(&hb, (REAL)(barX + holdX - 1), (REAL)(barY - 3),
                                (REAL)2, (REAL)(barH + 6));
            }
        }

        // ---- 右侧数值 ----
        {
            wchar_t buf[48];
            if (!on) wcscpy(buf, L"—");
            else if (st.micPeakDb <= -60.0f) wcscpy(buf, L"—");
            else swprintf(buf, 48, L"%.0f dB", (double)st.micPeakDb);
            StringFormat sf; sf.SetAlignment(StringAlignmentFar);
            sf.SetLineAlignment(StringAlignmentNear);
            SolidBrush b(on ? t.text : t.textFaint);
            Font fDb = MakeF(S(12), true);
            g.DrawString(buf, -1, &fDb,
                         RectF(card.X + card.Width - (REAL)S(60), (REAL)(barY - 3),
                               (REAL)S(46), (REAL)S(18)), &sf, (Brush*)&b);
        }

        // ---- 判定 / 说明 ----
        {
            const wchar_t* verdict;
            const wchar_t* tip = L"";
            Color vc = t.textFaint;
            if (!on) {
                verdict = st.T(L"测试未开始", L"Test is off");
                tip = st.T(L"点「开始测试」才会占用麦克风，平时不录音", 
                           L"Nothing is captured until you start the test");
            } else {
                verdict = st.T(L"未检测到输入", L"No input detected");
                tip = st.T(L"对着麦克风说句话试试", L"Say something to test");
                if (st.micActive) {
                    verdict = st.T(L"有信号 ✓", L"Signal OK ✓");
                    // 有信号时把"正在测哪个设备"显示出来
                    tip = st.micDevName.empty() ? L"" : st.micDevName.c_str();
                    vc = t.success;
                } else if (st.micSilentLong) {
                    // 连续完全没信号：最常见原因是麦克风杆抬起（H3PRO 抬起即静音）或已拆下
                    verdict = st.T(L"完全没有信号", L"No signal at all");
                    tip = st.T(L"麦克风杆抬起即静音；也确认麦克风是否已拆下",
                               L"Boom up = muted; also check the mic is attached");
                    vc = t.danger;
                } else if (st.micPeakDb > -55.0f) {
                    verdict = st.T(L"信号很弱", L"Very weak signal");
                    vc = t.warn;
                }
            }
            int vy = L.micTestY + S(68);
            TextLeft(g, card.X + (REAL)S(14), (REAL)vy, verdict, MakeF(S(11)), vc);
            if (tip[0])
                TextLeft(g, card.X + (REAL)S(150), (REAL)vy, tip, MakeF(S(11)), t.textFaint);
        }
    }

    // ================= 麦克风处理 =================
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.micCtlY - L.titleH + S(4)),
                 st.T(L"麦克风处理", L"Microphone processing"), fSec);

    // ★ 这四项都是 APO（Windows 音频驱动层）的处理，与耳机 DSP 无关。
    //   hpfAvailability / frcAvailability 为空只表示"耳机不回读状态"，不代表不能用。
    //   代价：下发后无法回读，所以界面用本地记录值显示（st.micOverride）。
    struct MicDef {
        const wchar_t* zh; const wchar_t* en;
        const wchar_t* hzh; const wchar_t* hen;
        int action; int cur;
    };
    int devVal[4] = {
        dev ? dev->micNrEnabled : 0,
        dev ? dev->micHpfEnabled : 0,
        dev ? dev->micFrcEnabled : 0,
        dev ? dev->micMetersEnabled : 0,
    };
    MicDef micDefs[4] = {
        { L"降噪", L"Noise reduction",
          L"抑制风扇、空调这类稳态底噪", L"Suppresses steady noise (fans, AC)",
          ACT_MIC_NR,     st.micOverride[0] >= 0 ? st.micOverride[0] : devVal[0] },
        { L"高通滤波", L"High-pass",
          L"切掉 80Hz 以下低频，减少轰隆声", L"Cuts rumble below ~80 Hz",
          ACT_MIC_HPF,    st.micOverride[1] >= 0 ? st.micOverride[1] : devVal[1] },
        { L"FRC 语音清晰", L"FRC clarity",
          L"增强人声清晰度，适合远场拾音", L"Boosts speech clarity for far-field use",
          ACT_MIC_FRC,    st.micOverride[2] >= 0 ? st.micOverride[2] : devVal[2] },
        { L"电平表", L"Level meter",
          L"让队友看到你的麦克风电平", L"Shows your mic level to teammates",
          ACT_MIC_METERS, st.micOverride[3] >= 0 ? st.micOverride[3] : devVal[3] },
    };

    Font fSeg = MakeF(S(11));
    bool canControl = (dev && dev->IsHeadset());
    for (int k = 0; k < 4; k++) {
        int ry = L.micCtlY + k * L.micRowH;
        RectF sr((REAL)(L.contentX + L.contentW - L.segW), (REAL)(ry + S(2)),
                 (REAL)L.segW, (REAL)S(26));
        std::vector<SegItem> items = { {st.T(L"关",L"Off"), canControl},
                                       {st.T(L"开",L"On"),  canControl} };
        int sel = canControl ? (micDefs[k].cur ? 1 : 0) : -1;
        DrawSeg(g, sr, items, sel, fSeg);

        // 标签（与控件居中对齐）+ 下方一行 hint
        StringFormat sfL; sfL.SetAlignment(StringAlignmentNear); sfL.SetLineAlignment(StringAlignmentCenter);
        SolidBrush bL(canControl ? t.text : t.textFaint);
        Font fName = MakeF(S(12));
        g.DrawString(st.T(micDefs[k].zh, micDefs[k].en), -1, &fName,
                     RectF((REAL)L.contentX, (REAL)ry, (REAL)L.labelW, (REAL)S(26)),
                     &sfL, (Brush*)&bL);

        SolidBrush bH(t.textFaint);
        Font fHint = MakeF(S(11));
        g.DrawString(st.T(micDefs[k].hzh, micDefs[k].hen), -1, &fHint,
                     RectF((REAL)L.contentX, (REAL)(ry + S(22)),
                           (REAL)(L.contentW - L.segW - S(16)), (REAL)S(18)),
                     &sfL, (Brush*)&bH);
    }

    // ================= 麦克风音量 =================
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.micVolY - L.titleH + S(4)),
                 st.T(L"麦克风音量", L"Microphone volume"), fSec);
    {
        int ry = L.micVolY;
        wchar_t buf[16];
        if (st.micVol >= 0) swprintf(buf, 16, L"%d", st.micVol);
        else wcscpy(buf, L"--");
        RectF tr((REAL)L.trackX, (REAL)(ry + S(3)), (REAL)L.trackW, (REAL)S(22));
        Slider(g, tr, st.micVol >= 0 ? st.micVol / 100.0 : 0.0, MakeF(S(11)), buf);

        StringFormat sfL; sfL.SetAlignment(StringAlignmentNear); sfL.SetLineAlignment(StringAlignmentCenter);
        SolidBrush bL(t.textDim);
        Font fL3 = MakeF(S(12));
        g.DrawString(st.T(L"采集音量", L"Capture level"), -1, &fL3,
                     RectF((REAL)L.contentX, (REAL)ry, (REAL)L.labelW, (REAL)S(28)),
                     &sfL, (Brush*)&bL);
    }

    // ================= 底部说明 =================
    {
        int ny = L.micVolY + S(34);
        Font fNote = MakeF(S(11));
        StringFormat sfN;
        SolidBrush bN(t.textFaint);
        g.DrawString(st.T(
            L"说明：降噪 / 高通 / FRC 走音频驱动下发（与官方软件同一通道），"
            L"但耳机不回读开关状态，所以这里显示的是你最后一次设置的值。",
            L"Note: NR / HPF / FRC are pushed through the audio driver (same path as the "
            L"official app). The headset does not report their state back, so the switch "
            L"shows the last value you set."),
            -1, &fNote,
            RectF((REAL)L.contentX, (REAL)ny, (REAL)L.contentW, (REAL)S(40)),
            &sfN, (Brush*)&bN);
        st.contentHeight = (float)(ny + S(40) - L.contentTop + S(20));
    }
}

// ---------------- 输出设备页 ----------------
inline void DrawDevices(Graphics& g, AppState& st) {
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    Layout L = ComputeLayout(st);

    Font fSec = MakeF(S(13), true);

    // ---- 输出 / 输入 标签 ----
    {
        RectF tabR((REAL)L.contentX, (REAL)L.devTabY, (REAL)S(220), (REAL)L.devTabH);
        std::vector<SegItem> items = {
            { st.T(L"播放设备", L"Playback"), true },
            { st.T(L"录音设备", L"Recording"), true },
        };
        DrawSeg(g, tabR, items, st.devTab, MakeF(S(11)));
    }

    bool isCapture = (st.devTab == 1);
    std::vector<Endpoint>* list = isCapture ? st.captureEndpoints : st.endpoints;
    const std::wstring& curId = isCapture ? st.currentInputId : st.currentOutputId;

    // ★ 不再重复一遍"播放设备/录音设备"（上面的标签已经写明了），
    //   这里改成一句用途说明，信息密度更高。
    {
        TextLeft(g, (REAL)L.contentX, (REAL)(L.devListY - L.titleH + S(6)),
                 isCapture ? st.T(L"当前默认录音设备标记为「当前默认」，点其它卡片即切换",
                                  L"The device marked Default is in use — click another to switch")
                           : st.T(L"当前默认播放设备标记为「当前默认」，点其它卡片即切换",
                                  L"The device marked Default is in use — click another to switch"),
                 MakeF(S(11)), t.textFaint);
    }

    if (!list) {
        st.contentHeight = (float)(L.devListY - L.contentTop + S(60));
        return;
    }

    // ★ 行序/行矩形全部来自 DevLayout()，和 HitTest 用同一个函数，杜绝错位
    DevRows dr = DevLayout(st, L, isCapture);
    bool hasVol = ((int)st.devVol.size() == (int)dr.idx.size() &&
                   (int)st.devMuted.size() == (int)dr.idx.size());

    int visibleIdx = 0;
    for (int r = 0; r < (int)dr.idx.size(); r++) {
        const Endpoint& ep = (*list)[dr.idx[r]];

        // 虚拟设备分组标题
        if (r == 0 || (dr.groupTitleY >= 0 && visibleIdx > 0 &&
                       (*list)[dr.idx[r]].kind == KIND_VIRTUAL &&
                       (*list)[dr.idx[r - 1]].kind != KIND_VIRTUAL)) {
            TextLeft(g, (REAL)L.contentX, (REAL)dr.groupTitleY,
                     isCapture ? st.T(L"虚拟设备 / 其它录音", L"Virtual & other inputs")
                               : st.T(L"虚拟设备 / 其它输出", L"Virtual & other outputs"),
                     MakeF(S(11), true), t.textFaint);
        }

        const RectF& rct = dr.row[r];
        bool cur = (ep.id == curId);
        bool hov = (st.hoverId == CID_ACTION && st.actionHint == ACT_OUTPUT &&
                    st.hoverIndex == visibleIdx);
        FillRound(g, rct, (REAL)8, hov ? t.surfaceHi : (cur ? t.accentSoft : t.surface));
        StrokeRound(g, rct, (REAL)8, cur ? t.accent : t.border, cur ? 1.4f : 1.0f);

        RectF ic(rct.X + (REAL)S(12), rct.Y + (REAL)S(15), (REAL)S(26), (REAL)S(26));
        FillRound(g, ic, (REAL)13, cur ? t.accent : t.surfaceHi);
        IconId dic = ICON_MUSIC;
        if (ep.kind == KIND_BT)           dic = ICON_BT;
        else if (ep.kind == KIND_EPOS)    dic = isCapture ? ICON_MIC : ICON_HEADSET;
        else if (ep.kind == KIND_REALTEK) dic = ICON_CHIP;
        else if (ep.kind == KIND_VIRTUAL) dic = ICON_SLIDERS;
        DrawIcon(g, RectF(ic.X + ic.Width * 0.28f, ic.Y + ic.Height * 0.28f,
                          ic.Width * 0.44f, ic.Height * 0.44f),
                 dic, cur ? Color(255,255,255,255) : t.textDim);

        Font fN = MakeF(S(13), cur);
        TextLeft(g, rct.X + (REAL)S(48), rct.Y + (REAL)S(9), ep.name.c_str(), fN, t.text);

        // 第二行：类型 · 采样率格式
        std::wstring sub;
        switch (ep.kind) {
        case KIND_BT:      sub = st.T(L"蓝牙", L"Bluetooth"); break;
        case KIND_EPOS: {
            // 端点属于哪条链路看名字：dongle 的端点带 "Dongle"，
            // 有线耳机/耳麦端点不带（Headset Earphone (EPOS H3PRO)）。
            bool dng = ep.name.find(L"Dongle") != std::wstring::npos;
            if (dng) sub = isCapture ? st.T(L"2.4 GHz 无线耳机麦克风", L"2.4 GHz headset mic")
                                     : st.T(L"2.4 GHz 无线耳机", L"2.4 GHz wireless headset");
            else     sub = isCapture ? st.T(L"耳机麦克风（USB 有线）", L"Headset mic (USB wired)")
                                     : st.T(L"耳机（USB 有线）", L"Headset (USB wired)");
            break;
        }
        case KIND_REALTEK: sub = st.T(L"主板声卡", L"Mainboard audio"); break;
        case KIND_VIRTUAL: {
            // 虚拟设备也分种类，别都叫"虚拟"
            if (ep.name.find(L"Broadcast") != std::wstring::npos) {
                sub = st.T(L"虚拟设备 · AI 降噪链", L"Virtual · AI noise cleanup");
                // Broadcast 的物理输入是它自己锁定的（按设备名），Windows 层看不到，
                // 这里把它日志里记录的真实输入如实显示出来 —— 否则用户会以为
                // "默认录音是我的耳机"，实际 Broadcast 还在啃主板麦。
                if (!st.bcastInput.empty() && isCapture) {
                    std::wstring nm = st.bcastInput;
                    // 去掉 "Microphone (" ... ")" 这类通用前缀，省宽度
                    size_t lp = nm.find(L'('), rp = nm.rfind(L')');
                    if (lp != std::wstring::npos && rp != std::wstring::npos && rp > lp + 1) {
                        std::wstring outer = nm.substr(0, lp);
                        while (!outer.empty() && outer.back() == L' ') outer.pop_back();
                        if (_wcsicmp(outer.c_str(), L"Microphone") == 0 ||
                            _wcsicmp(outer.c_str(), L"麦克风") == 0)
                            nm = nm.substr(lp + 1, rp - lp - 1);
                    }
                    sub += st.bcastInputOk
                             ? st.T(L"  ·  输入：", L"  ·  input: ") + nm
                             : st.T(L"  ·  输入已断开：", L"  ·  input missing: ") + nm;
                }
            }
            else if (ep.name.find(L"High Definition") != std::wstring::npos)
                sub = st.T(L"HDMI / DP 音频", L"HDMI / DP audio");
            else
                sub = st.T(L"虚拟设备", L"Virtual device");
            break;
        }
        default:           sub = st.T(L"其他", L"Other"); break;
        }
        if (!ep.fmt.empty()) sub += L"  ·  " + ep.fmt;
        // 蓝牙耳机：显示电量
        if (ep.kind == KIND_BT && ep.batt >= 0)
            sub += L"  ·  电量 " + std::to_wstring(ep.batt) + L"%";
        TextLeft(g, rct.X + (REAL)S(48), rct.Y + (REAL)S(31), sub.c_str(), MakeF(S(11)), t.textDim);

        // ---- 右侧：音量条 + 百分比 + 静音（当前默认设备不再占这一块）----
        if (hasVol) {
            int vol = st.devVol[r];
            bool muted = st.devMuted[r];

            // 轨道
            const RectF& tr = dr.track[r];
            FillRound(g, tr, (REAL)4, t.bg);
            if (vol > 0 && !muted) {
                RectF fill(tr.X, tr.Y, tr.Width * (vol / 100.0f), tr.Height);
                FillRound(g, fill, (REAL)4, cur ? t.accent : t.teal);
            }
            // 滑块头
            REAL hx = tr.X + tr.Width * (vol / 100.0f);
            Dot(g, hx, tr.Y + tr.Height / 2, (REAL)S(4),
                muted ? t.textFaint : (cur ? t.accent : t.text));

            // 百分比
            wchar_t vb[16];
            swprintf(vb, 16, L"%d%%", vol);
            TextCenter(g, dr.pct[r], vb, MakeF(S(10)),
                       muted ? t.textFaint : (cur ? t.text : t.textDim));

            // 静音按钮
            const RectF& mb = dr.mute[r];
            bool mhov = (st.hoverId == CID_ACTION && st.actionHint == ACT_DEV_MUTE &&
                         st.hoverIndex == visibleIdx);
            if (mhov) FillRound(g, mb, (REAL)7, t.surfaceHi);
            DrawIcon(g, RectF(mb.X + (REAL)S(5), mb.Y + (REAL)S(5),
                              mb.Width - (REAL)S(10), mb.Height - (REAL)S(10)),
                     muted ? ICON_MUTE : ICON_VOLUME,
                     muted ? t.danger : (mhov ? t.text : t.textDim));
        } else if (cur) {
            // 音量数据还没刷新出来时，至少把"当前默认"标出来
            StringFormat sf; sf.SetAlignment(StringAlignmentFar); sf.SetLineAlignment(StringAlignmentCenter);
            SolidBrush b(t.accent);
            RectF vr(rct.X + rct.Width - (REAL)S(150), rct.Y, (REAL)S(136), rct.Height);
            Font fCur = MakeF(S(12), true);
            g.DrawString(isCapture ? st.T(L"当前默认", L"Default input")
                                   : st.T(L"当前默认", L"Default output"),
                         -1, &fCur, vr, &sf, (Brush*)&b);
        }
        visibleIdx++;
    }

    // 窄带提示：16kHz 单声道录音发闷。
    // ★ 只针对「当前默认录音设备」提示：以前遍历所有 16k 端点，导致默认选了
    //   NVIDIA Broadcast（48k 输出）或主板 48k 声卡（Realtek）时，仍然一直挂着
    //   EPOS 耳机麦的 16 kHz 警告，看起来像在说当前设备，自相矛盾。
    // ★ 两种成因要分开说：硬件上限（独占探测也不支持 48k，Windows 里根本没有选项，
    //   不能再叫用户去改）vs 设备支持 48k 只是当前设成了 16k（可以引导去改）。
    bool narrowFix = false, narrowOpt = false;
    if (isCapture) {
        for (const auto& ep : *list) {
            if (ep.id != curId) continue;
            if (ep.fmt.empty()) break;
            if (ep.fmt.find(L"16000 Hz") != std::wstring::npos) {
                if (ep.fmtFixed16) narrowFix = true; else narrowOpt = true;
            }
            break;
        }
    }
    // 行循环结束后的 y（含虚拟分组标题）；DevRows 里能算出来
    int y = L.devListY;
    if (!dr.idx.empty()) {
        y = (int)dr.row.back().Y + (int)dr.row.back().Height + S(6);
    }
    if (narrowFix || narrowOpt) {
        RectF nb((REAL)L.contentX, (REAL)(y + S(2)), (REAL)L.contentW, (REAL)S(46));
        FillRound(g, nb, (REAL)8, t.surface);
        RectF bar(nb.X, nb.Y + (REAL)S(8), 3, nb.Height - (REAL)S(16));
        FillRound(g, bar, (REAL)1.5f, t.warn);
        const wchar_t* l1; const wchar_t* l2; const wchar_t* l3; const wchar_t* l4;
        if (narrowFix) {
            l1 = L"此麦克风硬件仅支持 16 kHz 单声道（Windows 里改不了），录音会偏闷。";
            l2 = L"可用麦克风 EQ / 语音增强补偿；要明显更清晰需改用 48 kHz 独立麦克风。";
            l3 = L"This mic only supports 16 kHz mono (hardware limit — Windows cannot change it), so it sounds muffled.";
            l4 = L"Compensate with mic EQ / voice enhance; for a real gain use a separate 48 kHz mic.";
        } else {
            l1 = L"检测到 16 kHz 单声道录音（语音通话模式），录出来会偏闷。";
            l2 = L"需在程序外手动改：控制面板 → 声音 → 录制 → 属性 → 高级 → 改为 48 kHz。";
            l3 = L"16 kHz mono recording (voice-call mode) sounds muffled.";
            l4 = L"Change it manually outside this app: Control Panel → Sound → Recording → Properties → Advanced → 48 kHz.";
        }
        TextLeft(g, nb.X + (REAL)S(12), nb.Y + (REAL)S(5),
                 st.T(l1, l3), MakeF(S(11)), t.warn);
        TextLeft(g, nb.X + (REAL)S(12), nb.Y + (REAL)S(23),
                 st.T(l2, l4), MakeF(S(11)), t.textDim);
        y += S(52);
    }

    // 底部说明
    {
        int ny = y + S(6);
        Font fNote = MakeF(S(11));
        StringFormat sfN;
        SolidBrush bN(t.textFaint);
        g.DrawString(st.T(
            L"提示：点击卡片即切换默认设备（同时作用于「默认」「通话」「多媒体」三种用途）。"
            L"采样率由设备自身能力决定，Windows 会按设备的混音格式输出。",
            L"Tip: click a card to make it the default (applies to Default, Communications "
            L"and Multimedia roles). The sample rate comes from the device's mix format."),
            -1, &fNote,
            RectF((REAL)L.contentX, (REAL)ny, (REAL)L.contentW, (REAL)S(36)),
            &sfN, (Brush*)&bN);
        st.contentHeight = (float)(ny + S(36) - L.contentTop + S(20));
    }
}

// ---------------- 混音器页（每应用音量） ----------------
inline void DrawMixer(Graphics& g, AppState& st) {
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    Layout L = ComputeLayout(st);

    SectionTitle(g, (REAL)L.contentX, (REAL)(L.mixY - L.titleH),
                 st.T(L"音量混音器", L"Volume mixer"), MakeF(S(13), true));

    if (st.mix.empty()) {
        TextLeft(g, (REAL)L.contentX, (REAL)L.mixY,
                 st.T(L"当前没有应用在占用扬声器。放点音乐或开个游戏再回来看看。",
                      L"No app is using the speaker right now. Play something and come back."),
                 MakeF(S(12)), t.textFaint);
        st.contentHeight = (float)(L.mixY + S(60) - L.contentTop);
        return;
    }

    int mx = L.contentX + L.contentW - S(12) - S(26);
    int px = mx - S(8) - S(40);
    int tx = px - S(8) - S(110);

    Font fN = MakeF(S(13));
    Font fS = MakeF(S(11));
    for (int i = 0; i < (int)st.mix.size(); i++) {
        const AppState::MixRow& r = st.mix[i];
        int ry = L.mixY + i * L.mixRowH;
        int cy = ry + S(21);

        TextLeft(g, (REAL)L.contentX, (REAL)(ry + S(2)), r.name.c_str(), fN, t.text);

        // 轨道
        RectF tr((REAL)tx, (REAL)(cy - S(4)), (REAL)S(110), (REAL)S(8));
        FillRound(g, tr, (REAL)4, t.bg);
        if (r.vol > 0 && !r.muted)
            FillRound(g, RectF(tr.X, tr.Y, tr.Width * (r.vol / 100.0f), tr.Height), (REAL)4, t.teal);
        Dot(g, tr.X + tr.Width * (r.vol / 100.0f), tr.Y + tr.Height / 2, (REAL)S(4),
            r.muted ? t.textFaint : t.text);

        wchar_t vb[16];
        swprintf(vb, 16, L"%d%%", r.muted ? 0 : r.vol);
        TextCenter(g, RectF((REAL)px, (REAL)(cy - S(10)), (REAL)S(40), (REAL)S(20)),
                   vb, MakeF(S(10)), r.muted ? t.textFaint : t.textDim);

        // 静音图标
        RectF mb((REAL)mx, (REAL)(cy - S(13)), (REAL)S(26), (REAL)S(26));
        bool hov = (st.hoverId == CID_ACTION && st.actionHint == ACT_MIX_MUTE &&
                    st.hoverIndex == i);
        if (hov) FillRound(g, mb, (REAL)7, t.surfaceHi);
        DrawIcon(g, RectF(mb.X + (REAL)S(5), mb.Y + (REAL)S(5),
                          mb.Width - (REAL)S(10), mb.Height - (REAL)S(10)),
                 r.muted ? ICON_MUTE : ICON_VOLUME,
                 r.muted ? t.danger : (hov ? t.text : t.textDim));
    }

    int y = L.mixY + (int)st.mix.size() * L.mixRowH + S(4);
    TextLeft(g, (REAL)L.contentX, (REAL)y,
             st.T(L"点喇叭图标 = 静音（记住之前的音量，再点恢复）；音量条只作用于这一个应用。",
                  L"Click the speaker icon to mute (volume is remembered); sliders affect that app only."),
             MakeF(S(11)), t.textFaint);
    st.contentHeight = (float)(y + S(30) - L.contentTop + S(20));
}

// ---------------- 应用规则页（profiles.txt 的界面化编辑） ----------------
inline void DrawApps(Graphics& g, AppState& st) {
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    Layout L = ComputeLayout(st);

    // ---- 总开关（与设置页同一项）----
    {
        int ry = L.appToggleY;
        bool hov = (st.hoverId == CID_ACTION && st.actionHint == ACT_SET_TOGGLE &&
                    st.hoverIndex == 5);
        if (hov) FillRound(g, RectF((REAL)L.contentX - (REAL)S(6), (REAL)(ry - S(4)),
                                    (REAL)(L.contentW + S(12)), (REAL)S(50)), (REAL)6, t.surface);
        TextLeft(g, (REAL)L.contentX, (REAL)ry, st.T(L"按应用自动切预设", L"Per-app presets"),
                 MakeF(S(13)), t.text);
        TextLeft(g, (REAL)L.contentX, (REAL)(ry + S(21)),
                 st.T(L"前台程序匹配时切换 EQ 预设与输出设备，切走后恢复（profiles.txt 支持 | device=）",
                      L"Switch the matching preset and output device; restore when the app leaves (supports | device=)"),
                 MakeF(S(11)), t.textFaint);
        REAL sw = (REAL)S(48), sh = (REAL)S(26);
        RectF sr((REAL)(L.contentX + L.contentW) - sw, (REAL)(ry + S(3)), sw, sh);
        bool on = st.setAppPreset;
        FillRound(g, sr, sh / 2, on ? t.accent : t.surfaceHi);
        REAL d2 = sh - (REAL)S(6);
        REAL kx = on ? (sr.X + sw - d2 - (REAL)S(3)) : (sr.X + (REAL)S(3));
        SolidBrush kb(on ? Color(255, 255, 255, 255) : t.textFaint);
        g.FillEllipse(&kb, kx, sr.Y + (REAL)S(3), d2, d2);
    }

    SectionTitle(g, (REAL)L.contentX, (REAL)(L.appListY - L.titleH + S(4)),
                 st.T(L"规则", L"Rules"), MakeF(S(13), true));

    Font fN = MakeF(S(12));
    Font fS = MakeF(S(11));
    for (int i = 0; i < (int)st.appRulesView.size(); i++) {
        int ry = L.appListY + i * L.appRowH;
        bool hov = (st.hoverId == CID_ACTION && st.actionHint == ACT_APP_DEL &&
                    st.hoverIndex == i);
        if (hov) FillRound(g, RectF((REAL)L.contentX - (REAL)S(6), (REAL)(ry - S(2)),
                                    (REAL)(L.contentW + S(12)), (REAL)(L.appRowH - S(4))),
                           (REAL)6, t.surface);
        // 进程名 + 预设名
        TextLeft(g, (REAL)L.contentX, (REAL)(ry + S(2)),
                 st.appRulesView[i].first.c_str(), fN, t.text);
        // 预设显示名
        std::wstring pn = st.appRulesView[i].second;
        for (const auto& p : st.presets)
            if (p.key == st.appRulesView[i].second) {
                pn = st.english ? p.en : p.zh;
                break;
            }
        std::wstring arrow = (std::wstring)L"→ " + pn;
        TextLeft(g, (REAL)L.contentX, (REAL)(ry + S(22)),
                 arrow.c_str(), fS, t.accent);

        // × 删除
        RectF xr((REAL)(L.contentX + L.contentW - S(12) - S(26)), (REAL)(ry + S(10)),
                 (REAL)S(26), (REAL)S(26));
        if (hov) FillRound(g, xr, (REAL)7, t.surfaceHi);
        DrawIcon(g, RectF(xr.X + (REAL)S(6), xr.Y + (REAL)S(6),
                          xr.Width - (REAL)S(12), xr.Height - (REAL)S(12)),
                 ICON_CLOSE, hov ? t.danger : t.textFaint);
    }
    if (st.appRulesView.empty()) {
        TextLeft(g, (REAL)L.contentX, (REAL)(L.appListY + S(6)),
                 st.T(L"还没有规则。用下面的按钮加一条：先选程序，再选它要用的预设。",
                      L"No rules yet. Add one below: pick a program, then its preset."),
                 MakeF(S(12)), t.textFaint);
    }

    // ---- 添加区 ----
    if (!st.appAddText.empty()) {
        // 已暂存进程名
        RectF chip((REAL)L.contentX, (REAL)L.appAddY, (REAL)S(220), (REAL)S(30));
        FillRound(g, chip, (REAL)7, t.accentSoft);
        StrokeRound(g, chip, (REAL)7, t.accent, 1.0f);
        TextLeftVC(g, chip, st.appAddText.c_str(), fN, t.text, (REAL)S(12));

        // 预设下拉按钮
        RectF pb((REAL)(L.contentX + L.contentW - S(12) - S(200)), (REAL)L.appAddY,
                 (REAL)S(200), (REAL)S(30));
        bool hov = (st.hoverId == CID_ACTION && st.actionHint == ACT_APP_PICKOPEN) ||
                   st.appPickOpen;
        FillRound(g, pb, (REAL)7, hov ? t.surfaceHi : t.surface);
        StrokeRound(g, pb, (REAL)7, st.appPickOpen ? t.accent : t.border, 1.0f);
        TextLeftVC(g, pb, st.T(L"选择预设…", L"Choose preset…"), fN, t.text, (REAL)S(10));
        RectF ico(pb.X + pb.Width - (REAL)S(22), pb.Y + (REAL)S(7), (REAL)S(16), (REAL)S(16));
        DrawIcon(g, ico, ICON_CHEVRON_DOWN, t.textDim);

        TextLeft(g, (REAL)(L.contentX + S(236)), (REAL)(L.appAddY + S(7)),
                 st.T(L"点进程名可重新输入", L"Click the name to retype it"),
                 fS, t.textFaint);
    }

    // 两个来源按钮
    {
        int halfW = (L.contentW - S(10)) / 2;
        struct B { const wchar_t* zh; const wchar_t* en; int act; };
        B bs[2] = {
            { st.T(L"捕获前台程序", L"Capture foreground app"), L"", ACT_APP_CAPTURE },
            { st.T(L"手动输入进程名", L"Type a process name"), L"", ACT_APP_MANUAL },
        };
        for (int k = 0; k < 2; k++) {
            REAL bx = (REAL)(L.contentX + k * (halfW + S(10)));
            RectF br(bx, (REAL)L.appBtnY, (REAL)halfW, (REAL)S(34));
            bool hov = (st.hoverId == CID_ACTION && st.actionHint == bs[k].act);
            FillRound(g, br, (REAL)8, hov ? t.surfaceHi : t.surface);
            StrokeRound(g, br, (REAL)8, t.border, 1.0f);
            TextCenter(g, br, bs[k].zh, MakeF(S(12)), hov ? t.text : t.textDim);
        }
    }

    // 输入态提示 / 说明
    int ny = L.appBtnY + S(44);
    if (st.appAddMode) {
        std::wstring tip = st.T(L"直接输入进程名（如 cs2.exe），Enter 确认，Esc 取消。当前：",
                                L"Type the process name (e.g. cs2.exe), Enter to confirm, Esc cancels. Now: ");
        TextLeft(g, (REAL)L.contentX, (REAL)ny, (tip + st.appAddText).c_str(),
                 MakeF(S(12)), t.accent);
    } else {
        TextLeft(g, (REAL)L.contentX, (REAL)ny,
                 st.T(L"进程名 = 任务管理器里的「名称」+ .exe，小写匹配。规则保存在 profiles.txt。",
                      L"Process name = the name in Task Manager + \".exe\", matched lowercase. Rules persist in profiles.txt."),
                 MakeF(S(11)), t.textFaint);
    }
    st.contentHeight = (float)(ny + S(30) - L.contentTop + S(20));
}

// 应用规则页的预设下拉浮层（最后画）
inline void DrawAppPickPopup(Graphics& g, AppState& st) {
    if (!st.appPickOpen) return;
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    Layout L = ComputeLayout(st);
    int n = (int)st.presets.size(); if (n > 12) n = 12;
    RectF pr((REAL)(L.contentX + L.contentW - S(12) - S(200)),
             (REAL)(L.appAddY + S(34)), (REAL)S(200), (REAL)(n * S(30) + S(8)));
    RectF sh(pr.X - 1, pr.Y + 2, pr.Width + 2, pr.Height + 3);
    FillRound(g, sh, (REAL)9, Color(90, 0, 0, 0));
    FillRound(g, pr, (REAL)8, t.surfaceHi);
    StrokeRound(g, pr, (REAL)8, t.borderHi, 1.0f);

    Font f = MakeF(S(12));
    for (int i = 0; i < n; i++) {
        RectF ir(pr.X + (REAL)S(4), pr.Y + (REAL)S(4) + (REAL)(i * S(30)),
                 pr.Width - (REAL)S(8), (REAL)S(30));
        bool hov = (st.hoverId == CID_APP_PICK && st.hoverIndex == i);
        if (hov) FillRound(g, ir, (REAL)6, t.surface);
        const eposfx::Preset& p = st.presets[i];
        TextLeftVC(g, ir, st.english ? p.en.c_str() : p.zh.c_str(), f, t.text, (REAL)S(10));
        TextRightVC(g, ir, p.key.c_str(), MakeF(S(10)), t.textFaint, (REAL)S(10));
    }
}

// ---------------- Equalizer APO 引导 / 安装浮层（应用内模态卡片） ----------------
// 设计目标：不要再弹系统 MessageBox —— 原生弹窗既割裂（系统浅色/字体不一致），
// 也装不下进度条、步骤说明这些真正的引导内容。这里用和主界面同一套主题绘制。
inline void DrawApoModal(Graphics& g, AppState& st) {
    if (!st.apoOpen) return;
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return (REAL)MulDiv(v, dd, 96); };
    const Theme& t = eui::T();

    // 模态遮罩：压暗整个窗口并吞掉底层交互
    {
        SolidBrush scrim(Color(168, 6, 8, 12));
        g.FillRectangle(&scrim, 0, 0, m.w, m.h);
    }

    RectF card = ApoModalCard(st);
    RectF sh(card.X - S(8), card.Y + S(6), card.Width + S(16), card.Height + S(14));
    FillRound(g, sh, (REAL)S(20), Color(90, 0, 0, 0));
    FillRound(g, card, (REAL)S(14), t.surfaceHi);
    StrokeRound(g, card, (REAL)S(14), t.borderHi, 1.2f);

    const bool eqRes = (st.apoMode == APO_MODE_EQTEST_RESULT);
    const bool failMode = (st.apoMode == APO_MODE_DLFAIL || st.apoMode == APO_MODE_RUNFAIL ||
                           st.apoMode == APO_MODE_WRITEFAIL ||
                           st.apoMode == APO_MODE_UNINSTALL_FAIL ||
                           st.apoMode == APO_MODE_DSFAIL ||
                           (eqRes && st.eqTestVerdict != 1));
    const wchar_t* title; const wchar_t* tag;
    switch (st.apoMode) {
    case APO_MODE_INSTALL:
        title = st.T(L"安装 Equalizer APO", L"Install Equalizer APO");
        tag   = st.T(L"通用输出 EQ · 通过官方 Equalizer APO 生效", L"Generic output EQ powered by the official Equalizer APO");
        break;
    case APO_MODE_DOWNLOADING:
        title = st.T(L"正在下载 Equalizer APO", L"Downloading Equalizer APO");
        tag   = st.T(L"EqualizerAPO-x64-1.4.2.exe · 约 12 MB", L"EqualizerAPO-x64-1.4.2.exe · about 12 MB");
        break;
    case APO_MODE_LAUNCHED:
        title = st.T(L"安装程序已启动", L"Installer launched");
        tag   = st.T(L"官方 Equalizer APO 安装向导", L"Official Equalizer APO setup");
        break;
    case APO_MODE_DLFAIL:
        title = st.T(L"下载失败", L"Download failed");
        tag   = st.T(L"未能获取官方安装包", L"Could not fetch the official installer");
        break;
    case APO_MODE_RUNFAIL:
        title = st.T(L"无法启动安装程序", L"Could not start the installer");
        tag   = st.T(L"安装包已下载到本地", L"The installer has been downloaded");
        break;
    case APO_MODE_WRITEFAIL:
        title = st.T(L"无法写入 Equalizer APO 配置", L"Could not write Equalizer APO config");
        tag   = st.T(L"已检测到 Equalizer APO", L"Equalizer APO was found");
        break;
    case APO_MODE_DSFAIL:
        title = st.T(L"无法启动 Device Selector", L"Could not start Device Selector");
        tag   = st.T(L"Equalizer APO 已安装", L"Equalizer APO is installed");
        break;
    case APO_MODE_EQTEST_CONFIRM:
        title = st.T(L"验证通用输出 EQ", L"Verify generic output EQ");
        tag   = st.T(L"回环实测：播放测试音并录回，测出真实频响", L"Loopback test: play test tones, record the real output, measure the response");
        break;
    case APO_MODE_EQTEST_RUN:
        title = st.T(L"正在测量 EQ…", L"Measuring EQ...");
        tag   = st.T(L"播放约 4 秒低音量测试音 · 请勿暂停或切换输出", L"About 4 s of quiet test tones · do not pause or change output");
        break;
    case APO_MODE_EQTEST_RESULT:
        title = st.T(L"EQ 自检结果", L"EQ self-test result");
        tag   = st.T(L"回环实测频响 vs 设置曲线（相对 1 kHz）", L"Loopback response vs configured curve (relative to 1 kHz)");
        break;
    case APO_MODE_UNINSTALL_CONFIRM:
        title = st.T(L"卸载 Equalizer APO？", L"Uninstall Equalizer APO?");
        tag   = st.T(L"可插拔：卸载后所有设备恢复直通，本程序其余功能不受影响", L"Pluggable: all devices go back to passthrough; the rest of this app keeps working");
        break;
    case APO_MODE_UNINSTALL_LAUNCHED:
        title = st.T(L"已启动 Equalizer APO 卸载程序", L"Equalizer APO uninstaller launched");
        tag   = st.T(L"按官方卸载向导完成即可", L"Finish the official uninstall wizard");
        break;
    case APO_MODE_UNINSTALL_FAIL:
        title = st.T(L"无法启动 Equalizer APO 卸载程序", L"Could not start the Equalizer APO uninstaller");
        tag   = st.T(L"通用输出 EQ 已先停用（如之前开启）", L"Generic output EQ has been switched off first (if it was on)");
        break;
    default:
        title = st.T(L"Equalizer APO", L"Equalizer APO");
        tag   = L"";
        break;
    }

    // ---- 标题区：图标块 + 标题 + 副标题 ----
    RectF tile(card.X + S(22), card.Y + S(20), S(38), S(38));
    FillRound(g, tile, (REAL)S(10), failMode ? t.surface : t.accentSoft);
    StrokeRound(g, tile, (REAL)S(10), failMode ? t.borderHi : t.accent, 1.0f);
    {
        REAL isz = S(20);
        DrawIcon(g, RectF(tile.X + (tile.Width - isz) / 2, tile.Y + (tile.Height - isz) / 2, isz, isz),
                 failMode ? ICON_EQ : ICON_EQ, failMode ? t.warn : t.accent);
    }
    TextLeft(g, card.X + S(72), card.Y + S(19), title, MakeF(S(15), true), t.text);
    TextLeft(g, card.X + S(72), card.Y + S(43), tag, MakeF(S(11)), t.textFaint);

    // 自动换行段落
    auto para = [&](const std::wstring& s, REAL x, REAL y, REAL w, REAL h, const Font& f, const Color& c) {
        if (s.empty()) return;
        StringFormat sf;
        sf.SetAlignment(StringAlignmentNear);
        sf.SetLineAlignment(StringAlignmentNear);
        sf.SetTrimming(StringTrimmingNone);
        SolidBrush b(c);
        g.DrawString(s.c_str(), -1, &f, RectF(x, y, w, h), &sf, &b);
    };

    const REAL bx = card.X + S(24);
    const REAL bw = card.Width - S(48);
    const REAL bodyTop = card.Y + S(78);

    if (st.apoMode == APO_MODE_INSTALL) {
        para(st.T(L"本程序不包含音频驱动，只把你的 9 段 EQ 曲线桥接给 Equalizer APO（免费开源，官方 1.4.2 x64，约 12 MB）。",
                  L"This app ships no audio driver. It only bridges your 9-band EQ curve into Equalizer APO "
                  L"(free, open source, official 1.4.2 x64, about 12 MB)."),
             bx, bodyTop, bw, S(46), MakeF(S(12)), t.text);

        // 四步流程 pill
        const wchar_t* steps[4] = {
            st.T(L"1  下载安装", L"1  Install"),
            st.T(L"2  勾选设备", L"2  Pick device"),
            st.T(L"3  按需重启", L"3  If asked"),
            st.T(L"4  回来启用", L"4  Enable"),
        };
        REAL gap = S(8);
        REAL pw = (bw - gap * 3) / 4;
        for (int i = 0; i < 4; i++) {
            RectF pr(bx + (REAL)i * (pw + gap), card.Y + S(132), pw, S(32));
            FillRound(g, pr, (REAL)S(8), t.surface);
            StrokeRound(g, pr, (REAL)S(8), t.border, 1.0f);
            TextCenter(g, pr, steps[i], MakeF(S(11)), i == 0 ? t.accent : t.textDim);
        }

        para(st.T(L"安装向导里（Configurator / Device Selector）勾选输出设备，例如 Speakers (Realtek(R) Audio)；按向导完成（多数机器无需重启，如提示重启再重启），再回来启用通用输出 EQ。",
                  L"In the installer wizard (Configurator / Device Selector), tick your output device (e.g. "
                  L"Speakers (Realtek(R) Audio)) and finish the wizard (usually no reboot is needed; reboot if it asks), "
                  L"then come back and enable Generic output EQ."),
             bx, card.Y + S(178), bw, S(72), MakeF(S(11)), t.textDim);

        TextLeft(g, bx, card.Y + S(254), st.T(L"官方来源：SourceForge · equalizerapo 1.4.2 · x64",
                                              L"Official source: SourceForge · equalizerapo 1.4.2 · x64"),
                 MakeF(S(11)), t.textFaint);
    } else if (st.apoMode == APO_MODE_DOWNLOADING) {
        para(st.T(L"正在从官方 SourceForge 下载安装包…", L"Downloading the installer from the official SourceForge page..."),
             bx, bodyTop, bw, S(24), MakeF(S(12)), t.text);

        // 进度条
        RectF track(bx, card.Y + S(112), bw, S(10));
        FillRound(g, track, (REAL)S(5), t.surface);
        StrokeRound(g, track, (REAL)S(5), t.border, 1.0f);
        float pg = st.apoProgress;
        if (pg >= 0.0f) {
            if (pg > 1.0f) pg = 1.0f;
            REAL fw = bw * (REAL)pg;
            if (fw > S(10)) {
                RectF fill(track.X, track.Y, fw, track.Height);
                FillRound(g, fill, (REAL)S(5), t.accent);
            }
        } else {
            // 不确定阶段：一小段滑块来回流动
            DWORD el = ::GetTickCount() - st.apoDlStartTick;
            float ph = (float)(el % 1400) / 1400.0f;
            REAL fw = S(110);
            REAL fx = track.X + (track.Width - fw) * (REAL)ph;
            RectF fill(fx, track.Y, fw, track.Height);
            FillRound(g, fill, (REAL)S(5), t.accent);
        }
        // 百分比 / 状态文字
        {
            wchar_t pb[64];
            if (pg >= 0.0f) swprintf(pb, 64, L"%.0f%%", pg * 100.0f);
            else wcscpy(pb, st.T(L"连接中…", L"Connecting..."));
            TextRightVC(g, RectF(bx, card.Y + S(128), bw, S(20)), pb, MakeF(S(11), true), t.accent, S(2));
        }
        para(st.T(L"下载完成后会自动启动安装程序（Windows 会请求管理员权限）。在安装向导里记得勾选输出设备。",
                  L"When the download finishes the installer starts automatically (Windows will ask for admin rights). "
                  L"Tick your output device in the installer wizard."),
             bx, card.Y + S(154), bw, S(46), MakeF(S(11)), t.textDim);
    } else if (st.apoMode == APO_MODE_LAUNCHED) {
        para(st.T(L"官方安装程序已启动，请在 Windows 的 UAC 提示里点「是」。",
                  L"The official installer has been launched. Allow it in the Windows UAC prompt."),
             bx, bodyTop, bw, S(42), MakeF(S(12)), t.text);
        const wchar_t* lines[3] = {
            st.T(L"在安装向导的 Configurator / Device Selector 里勾选输出设备，例如 Speakers (Realtek(R) Audio)",
                 L"Tick your output device in the installer's Configurator / Device Selector, e.g. Speakers (Realtek(R) Audio)"),
            st.T(L"完成安装（多数机器无需重启；如向导提示重启则重启）", L"Finish the install (usually no reboot needed; reboot if the wizard asks)"),
            st.T(L"回到本程序的「均衡器」页，点「启用通用输出 EQ」",
                 L"Come back to the Equalizer page and click \"Enable generic EQ\""),
        };
        for (int i = 0; i < 3; i++) {
            REAL ry = card.Y + S(124) + (REAL)i * S(42);
            RectF nb(bx, ry + S(4), S(22), S(22));
            FillRound(g, nb, (REAL)S(11), t.accentSoft);
            StrokeRound(g, nb, (REAL)S(11), t.accent, 1.0f);
            TextCenter(g, nb, std::to_wstring(i + 1).c_str(), MakeF(S(11), true), t.accent);
            para(lines[i], bx + S(32), ry, bw - S(32), S(40), MakeF(S(12)), t.textDim);
        }
    } else if (st.apoMode == APO_MODE_DLFAIL) {
        std::wstring msg = st.T(L"未能下载官方安装包：", L"Could not download the installer: ");
        msg += st.apoMsg;
        para(msg, bx, bodyTop, bw, S(52), MakeF(S(12)), t.text);
        para(st.T(L"可以点击「重试」，或打开官方下载页手动下载 EqualizerAPO-x64-1.4.2.exe 后运行安装。",
                  L"Click Retry, or open the official download page and run EqualizerAPO-x64-1.4.2.exe manually."),
             bx, card.Y + S(138), bw, S(60), MakeF(S(11)), t.textDim);
    } else if (st.apoMode == APO_MODE_RUNFAIL) {
        std::wstring msg = st.T(L"安装包已下载，但未能自动启动：", L"The installer was downloaded but could not be started: ");
        msg += L"\n";
        msg += st.apoMsg;
        para(msg, bx, bodyTop, bw, S(120), MakeF(S(12)), t.text);
        para(st.T(L"点「打开所在文件夹」，右键该安装包 →「以管理员身份运行」（需在程序外手动运行）。",
                  L"Click \"Open folder\", then right-click the installer → \"Run as administrator\" (manual step outside this app)."),
             bx, card.Y + S(204), bw, S(42), MakeF(S(11)), t.textDim);
    } else if (st.apoMode == APO_MODE_DSFAIL) {
        std::wstring msg = st.T(L"未能启动 Equalizer APO 的 DeviceSelector.exe：", L"Could not start Equalizer APO's DeviceSelector.exe: ");
        msg += L"\n";
        msg += st.apoMsg;
        para(msg, bx, bodyTop, bw, S(92), MakeF(S(12)), t.text);
        para(st.T(L"点「打开安装目录」，手动双击其中的 DeviceSelector.exe；也可以从开始菜单打开 Equalizer APO → Device Selector。",
                  L"Click \"Open install folder\" and run DeviceSelector.exe there manually; or open Equalizer APO → Device Selector from the Start menu."),
             bx, card.Y + S(196), bw, S(46), MakeF(S(11)), t.textDim);
    } else if (st.apoMode == APO_MODE_UNINSTALL_CONFIRM) {
        para(st.T(L"将先停用本程序的通用输出 EQ（清空 eposwitch_eq.txt），然后启动官方 Equalizer APO 卸载程序。",
                  L"This first switches off our generic output EQ (clears eposwitch_eq.txt), then launches the official "
                  L"Equalizer APO uninstaller."),
             bx, bodyTop, bw, S(46), MakeF(S(12)), t.text);
        para(st.T(L"卸载需要管理员权限（Windows 会弹 UAC）。卸载会移除 Equalizer APO 对所有音频设备的处理。之后可随时在本卡片重新安装。",
                  L"Uninstalling needs administrator rights (UAC prompt) and removes Equalizer APO's processing from all "
                  L"audio devices. You can reinstall anytime from this card."),
             bx, card.Y + S(140), bw, S(58), MakeF(S(11)), t.textDim);
        para(st.T(L"本程序的 EPOS 控制、混音器、设备切换等功能不受影响。",
                  L"EPOS control, mixer, device switching and the rest of this app are unaffected."),
             bx, card.Y + S(208), bw, S(24), MakeF(S(11)), t.textFaint);
    } else if (st.apoMode == APO_MODE_UNINSTALL_LAUNCHED) {
        para(st.T(L"官方卸载程序已启动，请在 Windows 的 UAC 提示里点「是」，再按卸载向导完成。",
                  L"The official uninstaller has been launched. Allow it in the UAC prompt and finish the wizard."),
             bx, bodyTop, bw, S(42), MakeF(S(12)), t.text);
        const wchar_t* lines[3] = {
            st.T(L"等待卸载向导结束", L"Wait for the uninstall wizard to finish"),
            st.T(L"回到本页，卡片会自动变成「未安装」", L"Come back here; the card switches to \"Not installed\" automatically"),
            st.T(L"如果向导提示重启 Windows，请重启", L"If the wizard asks to reboot Windows, reboot"),
        };
        for (int i = 0; i < 3; i++) {
            REAL ry = card.Y + S(124) + (REAL)i * S(42);
            RectF nb(bx, ry + S(4), S(22), S(22));
            FillRound(g, nb, (REAL)S(11), t.accentSoft);
            StrokeRound(g, nb, (REAL)S(11), t.accent, 1.0f);
            TextCenter(g, nb, std::to_wstring(i + 1).c_str(), MakeF(S(11), true), t.accent);
            para(lines[i], bx + S(32), ry, bw - S(32), S(40), MakeF(S(12)), t.textDim);
        }
    } else if (st.apoMode == APO_MODE_UNINSTALL_FAIL) {
        std::wstring msg = st.T(L"未能启动卸载程序：", L"Could not start the uninstaller: ");
        msg += L"\n";
        msg += st.apoMsg;
        para(msg, bx, bodyTop, bw, S(96), MakeF(S(12)), t.text);
        para(st.T(L"点「打开系统应用列表」，在 Windows 设置里手动卸载 Equalizer APO（需在程序外完成）。通用输出 EQ 已先停用。",
                  L"Click \"Open Apps list\" and uninstall Equalizer APO manually in Windows Settings (outside this app). Generic output EQ has been switched off first."),
             bx, card.Y + S(172), bw, S(42), MakeF(S(11)), t.textDim);
    } else if (st.apoMode == APO_MODE_EQTEST_CONFIRM) {
        if (!st.apoMsg.empty()) {
            para(st.T(L"检测到以下应用正在播放声音：", L"These apps are currently playing audio:"),
                 bx, card.Y + S(76), bw, S(22), MakeF(S(12)), t.text);
            para(st.apoMsg, bx, card.Y + S(98), bw, S(22), MakeF(S(12), true), t.warn);
        }
        para(st.T(L"测试会播放约 4 秒、9 个频点的低音量测试音，同时用系统回环把实际输出录回来测量。请先暂停上面的应用，再点「开始检测」。",
                  L"The test plays about 4 s of quiet test tones (9 bands) and records them back through system loopback. "
                  L"Pause those apps first, then click Start test."),
             bx, card.Y + S(124), bw, S(48), MakeF(S(11)), t.textDim);
        para(st.T(L"提示：音乐软件用正常的共享输出不会被覆盖；只有「WASAPI 独占」这类直通模式才会绕过系统 EQ。",
                  L"Note: shared-mode players never override the system EQ; only WASAPI exclusive output bypasses it."),
             bx, card.Y + S(176), bw, S(32), MakeF(S(10)), t.textFaint);
    } else if (st.apoMode == APO_MODE_EQTEST_RUN) {
        para(st.T(L"正在播放测试音并用回环采集实际输出…", L"Playing test tones and capturing the real output through loopback..."),
             bx, bodyTop, bw, S(24), MakeF(S(12)), t.text);
        RectF track(bx, card.Y + S(112), bw, S(10));
        FillRound(g, track, (REAL)S(5), t.surface);
        StrokeRound(g, track, (REAL)S(5), t.border, 1.0f);
        float pg = st.apoProgress;
        if (pg >= 0.0f) {
            if (pg > 1.0f) pg = 1.0f;
            REAL fw = bw * (REAL)pg;
            if (fw > S(10)) {
                RectF fill(track.X, track.Y, fw, track.Height);
                FillRound(g, fill, (REAL)S(5), t.accent);
            }
        } else {
            DWORD el = ::GetTickCount() - st.apoDlStartTick;
            float ph = (float)(el % 1400) / 1400.0f;
            REAL fw = S(110);
            REAL fx = track.X + (track.Width - fw) * (REAL)ph;
            RectF fill(fx, track.Y, fw, track.Height);
            FillRound(g, fill, (REAL)S(5), t.accent);
        }
        {
            wchar_t pb[64];
            if (pg >= 0.0f) swprintf(pb, 64, L"%d%%", (int)(pg * 100.0f + 0.5f));
            else wcscpy(pb, st.T(L"准备中…", L"Preparing..."));
            TextRightVC(g, RectF(bx, card.Y + S(128), bw, S(20)), pb, MakeF(S(11), true), t.accent, S(2));
        }
        para(st.T(L"共 9 个频段（32 Hz – 8 kHz），约 4 秒。测试期间请勿暂停或切换输出。现在隐藏浮层也可以，完成后会自动弹出结果。",
                  L"9 bands (32 Hz – 8 kHz), about 4 s. Do not pause or change output during the test. "
                  L"You can hide this card; the result pops up when done."),
             bx, card.Y + S(154), bw, S(40), MakeF(S(11)), t.textDim);
    } else if (st.apoMode == APO_MODE_EQTEST_RESULT) {
        const int v = st.eqTestVerdict;
        std::wstring vt, vsub;
        Color vfg, vbg;
        switch (v) {
        case 1:
            vt = st.T(L"已生效", L"Active");
            vsub = st.T(L"实测曲线与设置曲线吻合", L"Measured curve matches the configured curve");
            vfg = t.success; vbg = Color(255, 0x1C, 0x35, 0x2A); break;
        case 2:
            vt = st.T(L"未生效", L"Not active");
            vsub = st.T(L"实测接近平直，与设置不一致", L"Measured is near flat and does not match the settings");
            vfg = t.danger; vbg = t.dangerSoft; break;
        case 4:
            vt = st.T(L"曲线太平直，无法判断", L"Curve too flat to tell");
            vsub = st.T(L"各频段设置都接近 0 dB；请先把某个频段拉高或拉低再测", L"All bands are near 0 dB; boost or cut a band first, then test again");
            vfg = t.warn; vbg = Color(255, 0x3A, 0x2C, 0x1E); break;
        default:
            vt = st.T(L"未完成", L"Inconclusive");
            vsub = st.eqTestMsg.empty() ? st.T(L"未能完成测量", L"Measurement could not be completed") : st.eqTestMsg;
            vfg = t.warn; vbg = Color(255, 0x3A, 0x2C, 0x1E); break;
        }
        if (v == 1 || v == 2) {
            wchar_t nb[64];
            swprintf(nb, 64, st.T(L"最大偏差 %.2f dB", L"max deviation %.2f dB"), st.eqTestDevMax);
            vsub += L" · "; vsub += nb;
        }
        {
            RectF banner(bx, card.Y + S(76), bw, S(54));
            FillRound(g, banner, (REAL)S(10), vbg);
            TextLeft(g, banner.X + S(14), banner.Y + S(7), vt.c_str(), MakeF(S(14), true), vfg);
            para(vsub, banner.X + S(14), banner.Y + S(29), banner.Width - S(28), S(22), MakeF(S(11)), t.textDim);
        }
        if (v == 1 || v == 2) {
            // 表头
            const REAL cx[4] = { bx, bx + S(110), bx + S(220), bx + S(330) };
            const wchar_t* hd[4] = {
                st.T(L"频段", L"Band"), st.T(L"设置", L"Set"),
                st.T(L"实测", L"Measured"), st.T(L"偏差", L"Δ") };
            for (int k = 0; k < 4; k++)
                TextLeft(g, cx[k], card.Y + S(140), hd[k], MakeF(S(10), true), t.textFaint);
            static const wchar_t* kBand[9] = { L"32 Hz", L"64 Hz", L"125 Hz", L"250 Hz", L"500 Hz",
                                               L"1 kHz", L"2 kHz", L"4 kHz", L"8 kHz" };
            for (int i = 0; i < 9; i++) {
                REAL ry = card.Y + S(162 + i * 25);
                if (i % 2 == 0) {
                    RectF stripe(bx - S(6), ry - S(3), bw + S(12), S(24));
                    FillRound(g, stripe, (REAL)S(6), Color(255, 0x24, 0x29, 0x31));
                }
                wchar_t e1[32], m1[32], d1[32];
                swprintf(e1, 32, L"%+.1f dB", st.eqTestExp[i]);
                swprintf(m1, 32, L"%+.1f dB", st.eqTestMeas[i]);
                swprintf(d1, 32, L"%+.2f dB", st.eqTestMeas[i] - st.eqTestExp[i]);
                float dev = st.eqTestMeas[i] - st.eqTestExp[i];
                if (dev < 0) dev = -dev;
                Color dc = (v == 2 && dev > 1.5f) ? t.danger : (dev > 0.8f ? t.warn : t.textDim);
                TextLeft(g, cx[0], ry, kBand[i], MakeF(S(11)), t.text);
                TextLeft(g, cx[1], ry, e1, MakeF(S(11)), t.textDim);
                TextLeft(g, cx[2], ry, m1, MakeF(S(11), true), t.text);
                TextLeft(g, cx[3], ry, d1, MakeF(S(11), true), dc);
            }
            para(st.T(L"实测信号来自系统回环（APO 处理之后的实际输出）；±0.5 dB 内的差异属于测量误差。",
                      L"Measured through system loopback (the actual output after APO processing); differences within ±0.5 dB are measurement error."),
                 bx, card.Y + S(394), bw, S(36), MakeF(S(10)), t.textFaint);
            if (v == 2) {
                para(st.T(L"没生效时：点「Device Selector」勾选当前输出设备（按提示重启），再点「重新检测」。",
                          L"Not active? Click \"Device Selector\", tick the current output device (reboot if asked), then \"Run again\"."),
                     bx, card.Y + S(440), bw, S(34), MakeF(S(11)), t.warn);
            }
        } else {
            // 原因已在上方状态条里（vsub = eqTestMsg），这里不再重复，只给下一步
            para(st.T(L"提示：确认「均衡器」页顶部显示「通用输出 EQ 已生效」、默认输出正是要测的那台设备，且该设备已在 Device Selector 里勾选（管理卡片有「打开 Device Selector」按钮）。",
                      L"Tips: make sure the Equalizer page shows \"Generic output EQ is active\", the default output is the device under test, and it is ticked in the Device Selector (the management card has an \"Open Device Selector\" button)."),
                 bx, card.Y + S(146), bw, S(70), MakeF(S(11)), t.textDim);
        }
    } else { // WRITEFAIL
        std::wstring msg = st.T(L"已检测到 Equalizer APO，但启用桥接失败：", L"Equalizer APO was found, but enabling the bridge failed: ");
        msg += st.apoMsg;
        para(msg, bx, bodyTop, bw, S(56), MakeF(S(12)), t.text);
        para(st.T(L"先确认 config 目录可写（可点「打开配置目录」查看）；仍失败时需在程序外操作：退出本程序，右键 eposwitch.exe →「以管理员身份运行」，再回来打开这个开关。",
                  L"Check that the config folder is writable (use \"Open config folder\"); if it still fails, do this outside the app: quit, right-click eposwitch.exe → \"Run as administrator\", then turn this switch on again."),
             bx, card.Y + S(150), bw, S(56), MakeF(S(11)), t.textDim);
    }

    // ---- 底部按钮 ----
    RectF br[3]; int ids[3];
    int n = ApoBtnRects(st, br, ids);
    for (int k = 0; k < n; k++) {
        int id = ids[k];
        bool hov = (st.hoverId == CID_APO_BTN && st.hoverIndex == id);
        const bool danger = (id == APO_B_UNINSTALL);
        bool primary = (danger || id == APO_B_INSTALL || id == APO_B_RETRY || id == APO_B_OK ||
                        id == APO_B_TEST_START || id == APO_B_TEST_AGAIN);
        const wchar_t* label = L"";
        switch (id) {
        case APO_B_INSTALL:    label = st.T(L"下载并安装", L"Download & install"); break;
        case APO_B_OPENPAGE:   label = st.T(L"打开下载页", L"Open download page"); break;
        case APO_B_CANCEL:     label = st.T(L"取消", L"Cancel"); break;
        case APO_B_HIDE:       label = st.T(L"隐藏", L"Hide"); break;
        case APO_B_OK:         label = st.T(L"知道了", L"Got it"); break;
        case APO_B_RETRY:      label = st.T(L"重试", L"Retry"); break;
        case APO_B_OPENFOLDER: label = st.T(L"打开所在文件夹", L"Open folder"); break;
        case APO_B_OPENCFG:    label = st.T(L"打开配置目录", L"Open config folder"); break;
        case APO_B_TEST_START: label = st.T(L"开始检测", L"Start test"); break;
        case APO_B_TEST_AGAIN: label = st.T(L"重新检测", L"Run again"); break;
        case APO_B_UNINSTALL:  label = st.T(L"确认卸载", L"Uninstall"); break;
        case APO_B_DEVSEL:     label = st.T(L"Device Selector", L"Device Selector"); break;
        case APO_B_OPENINST:   label = st.T(L"打开安装目录", L"Open install folder"); break;
        case APO_B_OPENWINAPPS: label = st.T(L"打开系统应用列表", L"Open Apps list"); break;
        }
        if (primary) {
            Color bgc = danger ? (hov ? Color(255, 0xD2, 0x4A, 0x4A) : Color(255, 0xB8, 0x3A, 0x3A))
                        : (hov ? Color(255, 0x5C, 0xAA, 0xF4) : t.accent);
            FillRound(g, br[k], (REAL)S(8), bgc);
            TextCenter(g, br[k], label, MakeF(S(12), true), Color(255, 255, 255, 255));
        } else {
            FillRound(g, br[k], (REAL)S(8), hov ? t.surface : Color(255, 0x24, 0x29, 0x31));
            StrokeRound(g, br[k], (REAL)S(8), hov ? t.borderHi : t.border, 1.0f);
            TextCenter(g, br[k], label, MakeF(S(12)), hov ? t.text : t.textDim);
        }
    }
}

// ---------------- 均衡器页（Equalizer APO） ----------------
inline void DrawEqPage(Graphics& g, AppState& st) {
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    Layout L = ComputeLayout(st);
    Font fSec = MakeF(S(13), true);

    auto para = [&](const std::wstring& txt, REAL x, REAL y, REAL w, REAL h, const Font& f, const Color& c) {
        if (txt.empty()) return;
        StringFormat sf;
        sf.SetAlignment(StringAlignmentNear);
        sf.SetLineAlignment(StringAlignmentNear);
        sf.SetTrimming(StringTrimmingNone);
        SolidBrush b(c);
        g.DrawString(txt.c_str(), -1, &f, RectF(x, y, w, h), &sf, &b);
    };

    // 当前默认输出名 / 状态
    std::wstring curName;
    if (st.endpoints)
        for (const auto& ep : *st.endpoints)
            if (ep.id == st.currentOutputId) { curName = ep.name; break; }
    const bool curEpos = CurrentOutputIsEpos(st);
    const bool inst = st.apoInstalled;
    const bool hooked = st.apoHooked;
    int state = 4;
    if (curEpos) state = 3;        // 当前输出是 EPOS 时优先按「耳机 DSP」呈现，APO 装没装/开没开都不改变这一点
    else if (!inst) state = 0;
    else if (!st.setApoEq) state = 1;
    else if (hooked) state = 2;

    const Color stateCol = (state == 2 || state == 3) ? t.accent : (state == 1 ? t.textDim : t.warn);

    // ---- Hero 状态卡 ----
    {
        RectF card((REAL)L.contentX, (REAL)L.eqpHeroY, (REAL)L.contentW, (REAL)L.eqpHeroH);
        FillRound(g, card, (REAL)10, t.surface);
        StrokeRound(g, card, (REAL)10, stateCol, 1.0f);
        RectF bar(card.X + (REAL)S(14), card.Y + (REAL)S(14), (REAL)S(3), card.Height - (REAL)S(28));
        FillRound(g, bar, (REAL)S(1.5f), stateCol);

        const wchar_t* title = L"";
        std::wstring desc;
        switch (state) {
        case 0:
            title = st.T(L"Equalizer APO 未安装", L"Equalizer APO is not installed");
            desc = st.T(L"Equalizer APO 是免费开源的系统级音频处理组件。安装并启用后，每个非 EPOS 输出（有线、蓝牙、主板声卡）各有自己的 9 段曲线，经它对所有应用生效。",
                        L"Equalizer APO is a free, open-source system audio processor. Once installed and enabled, each non-EPOS output (wired, Bluetooth, motherboard audio) gets its own 9-band curve applied through it to all apps.");
            break;
        case 1:
            title = st.T(L"通用输出 EQ 未启用", L"Generic output EQ is off");
            desc = st.T(L"Equalizer APO 已安装。启用后，各非 EPOS 输出按自己的独立曲线生效；EPOS 耳机始终由耳机 DSP 处理，不经过 APO。",
                        L"Equalizer APO is installed. When enabled, every non-EPOS output follows its own curve; the EPOS headset always uses its own DSP and bypasses APO.");
            break;
        case 2:
            title = st.T(L"通用输出 EQ 已生效", L"Generic output EQ is active");
            desc = st.T(L"Equalizer APO 正在当前输出上实时处理所有应用的声音。这是该输出自己的独立曲线：切换预设或拖动曲线会立即重写配置，无需重启。",
                        L"Equalizer APO is processing all system audio on the current output. This is this output's own curve: changing presets or dragging bands rewrites the config live, no reboot needed.");
            if (st.eposOnline)
                desc += st.T(L" EPOS 耳机保留自己的曲线（由耳机 DSP 执行），不受这里改动影响。",
                             L" The EPOS headset keeps its own curve (run by its DSP) and is not affected by edits here.");
            break;
        case 3:
            title = st.T(L"由 EPOS 耳机处理 · 不经过 APO", L"Handled by the EPOS headset · APO bypassed");
            if (!inst) {
                desc = st.T(L"当前默认输出是 EPOS 耳机：EQ 走耳机自己的 DSP（在「声音」页调整），不经过 Equalizer APO。需要给有线 / 蓝牙 / 主板声卡调 EQ 时，再在下方安装 Equalizer APO。",
                            L"The current default output is the EPOS headset: its EQ runs in the headset DSP (Sound page) and bypasses Equalizer APO. Install Equalizer APO below if you later want EQ on wired / Bluetooth / motherboard outputs.");
            } else if (!st.setApoEq) {
                desc = st.T(L"当前默认输出是 EPOS 耳机：EQ 走耳机自己的 DSP（在「声音」页调整），不经过 Equalizer APO。通用输出 EQ 未启用；启用后，各外接输出会按各自的独立曲线生效。",
                            L"The current default output is the EPOS headset: its EQ runs in the headset DSP (Sound page) and bypasses Equalizer APO. Generic output EQ is off; once enabled, each external output uses its own curve.");
            } else {
                desc = st.T(L"当前默认输出是 EPOS 耳机：EQ 走耳机自己的 DSP（在「声音」页调整），不经过 Equalizer APO。每个外接输出各存自己的 9 段曲线，切换到下面已挂载的输出时由 APO 按那台设备的曲线处理。",
                            L"The current default output is the EPOS headset: its EQ runs in the headset DSP (Sound page) and bypasses Equalizer APO. Each external output has its own 9-band curve; APO applies that device's curve when you switch to a hooked output below.");
            }
            break;
        default:
            title = st.T(L"当前输出未挂载 APO", L"Current output is not hooked by APO");
            desc = st.T(L"当前默认输出尚未在 Equalizer APO 中挂载，曲线暂时没有作用到它。点右侧「打开 Device Selector」勾选这个输出（按提示重启 Windows），回来即可生效。",
                        L"The current default output is not hooked in Equalizer APO, so the curve does nothing on it yet. Click \"Open Device Selector\", tick this output (reboot if asked), then come back.");
            break;
        }
        TextLeft(g, card.X + (REAL)S(30), card.Y + (REAL)S(11), title, MakeF(S(14), true), t.text);
        para(desc, card.X + (REAL)S(30), card.Y + (REAL)S(40), card.Width - (REAL)S(46), (REAL)S(58),
             MakeF(S(11)), t.textDim);

        // 底部左：当前默认输出
        std::wstring curLine = std::wstring(st.T(L"当前默认输出：", L"Current output: ")) +
                               (curName.empty() ? st.T(L"（未检测到）", L"(none)") : curName);
        TextLeftVC(g, RectF(card.X + (REAL)S(30), (REAL)L.eqpHeroBtnY,
                            card.Width - (REAL)S(46) - (REAL)L.eqpHeroBtnW - (REAL)S(12), (REAL)L.eqpHeroBtnH),
                   curLine.c_str(), MakeF(S(11)), t.textFaint, S(0));

        // 底部右：上下文主按钮
        int cta = EqpHeroCta(st);
        if (cta != -1) {
            RectF hb((REAL)L.eqpHeroBtnX, (REAL)L.eqpHeroBtnY, (REAL)L.eqpHeroBtnW, (REAL)L.eqpHeroBtnH);
            bool hov = (cta == -2) ? (st.hoverId == CID_ACTION && st.actionHint == ACT_EQ_TEST)
                      : (cta == -3) ? (st.hoverId == CID_ACTION && st.actionHint == ACT_GOTO_SOUND)
                      : (st.hoverId == CID_APO_MANAGE && st.hoverIndex == cta);
            const wchar_t* lbl = cta == APO_M_INSTALL ? st.T(L"下载并安装", L"Download & install")
                               : cta == APO_M_TOGGLE  ? st.T(L"启用通用输出 EQ", L"Enable generic EQ")
                               : cta == APO_M_DEVSEL  ? st.T(L"打开 Device Selector", L"Open Device Selector")
                               : cta == -3            ? st.T(L"打开「声音」页", L"Open Sound page")
                                                      : st.T(L"验证 EQ 生效", L"Verify EQ");
            FillRound(g, hb, (REAL)8, hov ? Color(255, 0x5C, 0xAA, 0xF4) : t.accent);
            TextCenter(g, hb, lbl, MakeF(S(12), true), Color(255, 255, 255, 255));
        }
    }

    // ---- 均衡曲线（9 段，可拖动；与声音页共用同一份 speakerEq）----
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.eqpCurveTitleY + S(4)),
                 st.T(L"均衡曲线（9 段）", L"EQ curve (9 bands)"), fSec);
    {
        const wchar_t* curveSub = L"";
        if (curEpos)
            curveSub = st.T(L"独立曲线 · 正在写入 EPOS 耳机 DSP", L"Per-device curve · live to EPOS headset DSP");
        else if (!inst || !st.setApoEq)
            curveSub = st.T(L"独立曲线 · 通用输出 EQ 未开启", L"Per-device curve · generic output EQ is off");
        else if (hooked)
            curveSub = st.T(L"独立曲线 · 经 APO 实时作用于当前输出", L"Per-device curve · live via APO on current output");
        else
            curveSub = st.T(L"独立曲线 · 当前输出未挂载 APO，暂未生效", L"Per-device curve · current output not hooked (not applied)");
        TextRightVC(g, RectF((REAL)L.contentX, (REAL)L.eqpCurveTitleY, (REAL)L.contentW, (REAL)L.titleH),
                    curveSub, MakeF(S(10)), t.textFaint, S(0));
    }
    {
        RectF card((REAL)L.contentX, (REAL)L.eqpCurveY, (REAL)L.contentW, (REAL)L.eqpCurveH);
        FillRound(g, card, (REAL)10, t.surface);
        StrokeRound(g, card, (REAL)10, t.border, 1.0f);

        // 预设 chips（4 列均分，可多行）
        const int nP = PresetCount(st);
        const int cols = L.eqpChipCols;
        const REAL gap = (REAL)L.eqpChipGap;
        const REAL cw = (card.Width - (REAL)S(28) - gap * (REAL)(cols - 1)) / (REAL)cols;
        for (int i = 0; i < nP; i++) {
            int r = i / cols, c = i % cols;
            RectF cr(card.X + (REAL)S(14) + (REAL)c * (cw + gap),
                     (REAL)L.eqpChipY + (REAL)r * (REAL)(L.eqpChipH + L.eqpChipGap),
                     cw, (REAL)L.eqpChipH);
            bool sel = (i == st.currentPreset);
            bool hov = (st.hoverId == CID_PRESET_BASE && st.hoverIndex == i);
            FillRound(g, cr, (REAL)7, sel ? t.accentSoft : (hov ? t.surfaceHi : Color(255, 0x24, 0x29, 0x31)));
            if (sel) StrokeRound(g, cr, (REAL)7, t.accent, 1.0f);
            const eposfx::Preset& p = st.presets[i];
            std::wstring nm = st.english ? p.en : p.zh;
            if (nm.size() > 14) nm = nm.substr(0, 13) + L"…";
            TextCenter(g, cr, nm.c_str(), MakeF(S(11), sel), sel ? t.accent : (hov ? t.text : t.textDim));
        }

        // 9 段曲线（几何与 HitTest / 拖动一致：plotX = contentX+40, plotW = contentW-56）
        const REAL plotX = card.X + (REAL)S(40);
        const REAL plotW = card.Width - (REAL)S(56);
        const REAL top = (REAL)L.eqpPlotY;
        const REAL h = (REAL)L.eqpPlotH;
        const REAL mid = top + h / 2;
        Pen ml(t.border, 1.0f);
        g.DrawLine(&ml, plotX, mid, plotX + plotW, mid);
        Font fTick = MakeF(S(9));
        StringFormat sfTick; sfTick.SetAlignment(StringAlignmentFar); sfTick.SetLineAlignment(StringAlignmentCenter);
        SolidBrush brt(t.textFaint);
        g.DrawString(L"+6", -1, &fTick, RectF(card.X + (REAL)S(8), top - (REAL)S(8), (REAL)S(24), (REAL)16), &sfTick, &brt);
        g.DrawString(L"0",  -1, &fTick, RectF(card.X + (REAL)S(8), mid - (REAL)S(8), (REAL)S(24), (REAL)16), &sfTick, &brt);
        g.DrawString(L"-6", -1, &fTick, RectF(card.X + (REAL)S(8), top + h - (REAL)S(8), (REAL)S(24), (REAL)16), &sfTick, &brt);

        const REAL bandW = plotW / 9.0f;
        REAL prevX = 0, prevY = 0;
        for (int b = 0; b < 9; b++) {
            REAL cx = plotX + bandW * (b + 0.5f);
            REAL cy = mid - (REAL)(st.sound.speakerEq[b] / 6.0 * (h / 2));
            if (b > 0) { Pen sp(t.accent, (REAL)2); g.DrawLine(&sp, prevX, prevY, cx, cy); }
            prevX = cx; prevY = cy;
        }
        for (int b = 0; b < 9; b++) {
            REAL cx = plotX + bandW * (b + 0.5f);
            REAL cy = mid - (REAL)(st.sound.speakerEq[b] / 6.0 * (h / 2));
            bool act = (st.hoverId == CID_EQ_BASE && st.hoverIndex == b);
            Dot(g, cx, cy, (REAL)S(4.5), act ? Color(255, 255, 255, 255) : t.accent);
            static const wchar_t* kF[9] = { L"32", L"64", L"125", L"250", L"500", L"1K", L"2K", L"4K", L"8K" };
            StringFormat cf; cf.SetAlignment(StringAlignmentCenter);
            g.DrawString(kF[b], -1, &fTick,
                         RectF(cx - bandW / 2, top + h + (REAL)S(4), bandW, (REAL)16), &cf, &brt);
        }
    }

    // ---- 三按钮：保存为预设 / 清除均衡 / 验证 EQ 生效 ----
    {
        const int gapB = S(10);
        const int bw = (L.contentW - 2 * gapB) / 3;
        const int acts[3] = { ACT_SAVE, ACT_CLEAR_EQ, ACT_EQ_TEST };
        const wchar_t* labels[3] = { st.T(L"保存为预设", L"Save as preset"),
                                     st.T(L"清除均衡", L"Reset EQ to flat"),
                                     st.T(L"验证 EQ 生效", L"Verify EQ") };
        for (int k = 0; k < 3; k++) {
            RectF br((REAL)(L.contentX + k * (bw + gapB)), (REAL)L.eqpActY, (REAL)bw, (REAL)S(m.btnH));
            const bool dis = (acts[k] == ACT_EQ_TEST && curEpos);   // EPOS 输出测不了 APO
            bool hov = !dis && (st.hoverId == CID_ACTION && st.actionHint == acts[k]);
            FillRound(g, br, (REAL)8, hov ? t.surfaceHi : t.surface);
            StrokeRound(g, br, (REAL)8, t.border, 1.0f);
            TextCenter(g, br, labels[k], MakeF(S(12)), dis ? t.textFaint : (hov ? t.text : t.textDim));
        }
        if (L.eqpHintH > 0) {
            TextLeftVC(g, RectF((REAL)L.contentX, (REAL)L.eqpHintY, (REAL)L.contentW, (REAL)L.eqpHintH),
                       st.T(L"「验证 EQ 生效」用系统回环测量，测不到 EPOS 耳机 DSP；切到 Realtek / 蓝牙等输出后再验证。",
                            L"\"Verify EQ\" uses system loopback and cannot measure the EPOS headset DSP; switch to a wired / Bluetooth output to verify."),
                       MakeF(S(10)), t.textFaint, S(0));
        }
    }

    // ---- 作用输出（每个输出是否已挂载 APO）----
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.eqpOutTitleY + S(4)),
                 st.T(L"作用输出", L"Outputs"), fSec);
    {
        int nHooked = 0, nApp = 0;
        if (st.endpoints && st.epHooked.size() == st.endpoints->size()) {
            for (size_t i = 0; i < st.endpoints->size(); i++) {
                const auto& ep = (*st.endpoints)[i];
                if (ep.kind == KIND_EXCLUDED || ep.kind == KIND_EPOS) continue;
                nApp++;
                if (st.epHooked[i]) nHooked++;
            }
        }
        std::wstring hb;
        if (inst) {
            wchar_t tmp[96];
            swprintf(tmp, 96, st.T(L"已挂载 %d / %d 个输出", L"%d of %d outputs hooked"), nHooked, nApp);
            hb = tmp;
        } else {
            hb = st.T(L"安装 Equalizer APO 后可用", L"Available after installing Equalizer APO");
        }
        TextRightVC(g, RectF((REAL)L.contentX, (REAL)L.eqpOutTitleY, (REAL)L.contentW, (REAL)L.titleH),
                    hb.c_str(), MakeF(S(10)), t.textFaint, S(0));

        RectF card((REAL)L.contentX, (REAL)L.eqpOutY, (REAL)L.contentW, (REAL)L.eqpOutH);
        FillRound(g, card, (REAL)10, t.surface);
        StrokeRound(g, card, (REAL)10, t.border, 1.0f);
        TextLeftVC(g, RectF(card.X + (REAL)S(14), card.Y, card.Width - (REAL)S(28), (REAL)L.eqpOutHdrH),
                   st.T(L"每个输出各有独立曲线（这里只显示 APO 挂载状态）；只有已挂载的才能执行 APO。EPOS 耳机始终走耳机 DSP。",
                        L"Each output has its own curve (hook state shown here); only hooked ones run APO. EPOS always uses its own DSP."),
                   MakeF(S(10)), t.textFaint, S(0));

        int y = (int)card.Y + L.eqpOutHdrH;
        bool any = false;
        int row = 0;
        if (st.endpoints) {
            for (size_t ei = 0; ei < st.endpoints->size(); ei++) {
                const auto& ep = (*st.endpoints)[ei];
                if (ep.kind == KIND_EXCLUDED) continue;
                any = true;
                RectF rr(card.X + (REAL)S(10), (REAL)y, card.Width - (REAL)S(20), (REAL)(L.eqpHOutRowH - 4));
                if (row > 0) {
                    Pen sep(t.border, 1.0f);
                    g.DrawLine(&sep, rr.X + (REAL)S(6), rr.Y, rr.X + rr.Width - (REAL)S(6), rr.Y);
                }
                IconId dic = ICON_MUSIC;
                if (ep.kind == KIND_BT) dic = ICON_BT;
                else if (ep.kind == KIND_EPOS) dic = ICON_HEADSET;
                else if (ep.kind == KIND_REALTEK) dic = ICON_CHIP;
                else if (ep.kind == KIND_VIRTUAL) dic = ICON_SLIDERS;
                DrawIcon(g, RectF(rr.X + (REAL)S(4), rr.Y + (REAL)S(9), (REAL)S(18), (REAL)S(18)),
                         dic, t.textDim);

                const bool isCur = (ep.id == st.currentOutputId);
                const bool eposEp = (ep.kind == KIND_EPOS);
                const bool hk = (ei < st.epHooked.size()) ? (st.epHooked[ei] != 0) : false;

                // 右侧状态chip
                const REAL chipW = (REAL)S(92), chipH = (REAL)S(24);
                REAL chipX = rr.X + rr.Width - chipW - (REAL)S(4);
                REAL chipY = rr.Y + (rr.Height - chipH) / 2;
                const wchar_t* chipTxt;
                Color chipFg, chipBg;
                if (eposEp) {
                    chipTxt = st.T(L"耳机 DSP", L"Headset DSP");
                    chipFg = t.textDim; chipBg = t.surfaceHi;
                } else if (!inst) {
                    chipTxt = st.T(L"未安装 APO", L"No APO");
                    chipFg = t.textFaint; chipBg = t.surfaceHi;
                } else if (hk) {
                    chipTxt = st.T(L"已挂载", L"Hooked");
                    chipFg = t.accent; chipBg = t.accentSoft;
                } else {
                    chipTxt = st.T(L"未挂载", L"Not hooked");
                    chipFg = t.warn; chipBg = Color(255, 0x3A, 0x2C, 0x1E);
                }
                RectF chip(chipX, chipY, chipW, chipH);
                FillRound(g, chip, chipH / 2, chipBg);
                TextCenter(g, chip, chipTxt, MakeF(S(10), true), chipFg);

                // 当前默认 badge
                REAL nameRight = chipX - (REAL)S(8);
                if (isCur) {
                    const REAL curW = (REAL)S(64), curH = (REAL)S(22);
                    RectF cb(chipX - (REAL)S(8) - curW, rr.Y + (rr.Height - curH) / 2, curW, curH);
                    FillRound(g, cb, curH / 2, t.surfaceHi);
                    TextCenter(g, cb, st.T(L"当前默认", L"Default"), MakeF(S(10)), t.textDim);
                    nameRight = cb.X - (REAL)S(8);
                }
                TextLeftVC(g, RectF(rr.X + (REAL)S(30), rr.Y, nameRight - (rr.X + (REAL)S(30)), rr.Height),
                           ep.name.c_str(), MakeF(S(12)), ep.kind == KIND_EXCLUDED ? t.textFaint : t.text, S(0));
                row++;
                y += L.eqpHOutRowH;
            }
        }
        if (!any) {
            TextLeftVC(g, RectF(card.X + (REAL)S(14), (REAL)y, card.Width - (REAL)S(28), (REAL)L.eqpHOutRowH),
                       st.T(L"未检测到可用的播放设备", L"No playback devices detected"),
                       MakeF(S(11)), t.textFaint, S(0));
        }
    }

    // ---- 管理卡片（安装 / 启停 / Device Selector / 配置目录 / 卸载）----
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.eqpMgrTitleY + S(4)),
                 st.T(L"Equalizer APO 管理", L"Equalizer APO management"), fSec);
    {
        RectF card((REAL)L.contentX, (REAL)L.eqpMgrY, (REAL)L.contentW, (REAL)L.eqpMgrH);
        FillRound(g, card, (REAL)10, t.surface);
        StrokeRound(g, card, (REAL)10, inst && st.setApoEq ? t.accent : t.border, 1.0f);

        Color dc = !inst ? t.warn : (st.setApoEq ? t.success : t.textDim);
        SolidBrush db(dc);
        g.FillEllipse(&db, card.X + (REAL)S(16), card.Y + (REAL)S(16), (REAL)S(8), (REAL)S(8));
        const wchar_t* title = !inst ? st.T(L"未安装（可选组件）", L"Not installed (optional)")
                              : (st.setApoEq ? st.T(L"已安装 · 通用输出 EQ 已启用", L"Installed · Generic output EQ active")
                                             : st.T(L"已安装 · 通用输出 EQ 未启用", L"Installed · Generic output EQ off"));
        TextLeft(g, card.X + (REAL)S(32), card.Y + (REAL)S(11), title, MakeF(S(13), true), inst ? t.text : t.warn);

        if (inst) {
            para(st.T(L"已安装：各输出的独立曲线通过 Equalizer APO 桥接到已挂载的非 EPOS 输出；每台设备需先在 Device Selector 勾选，改动后可能需要重启。",
                      L"Installed: each output's own curve is bridged through Equalizer APO to hooked non-EPOS outputs. Each device must be ticked in Device Selector first; a reboot may be needed after changes."),
                 card.X + (REAL)S(16), card.Y + (REAL)S(36), card.Width - (REAL)S(32), (REAL)S(38),
                 MakeF(S(11)), t.textDim);
        } else {
            para(st.T(L"Equalizer APO 是可选的开源系统级音频组件，本程序不含驱动，不装不影响 EPOS 和其他功能。安装后可把 9 段 EQ 应用到有线 / 蓝牙 / 主板声卡等输出。",
                      L"Equalizer APO is an optional open-source system audio component; this app ships no driver. Install it to apply the 9-band EQ to wired / Bluetooth / motherboard outputs."),
                 card.X + (REAL)S(16), card.Y + (REAL)S(36), card.Width - (REAL)S(32), (REAL)S(38),
                 MakeF(S(11)), t.textDim);
        }

        RectF br[4]; int acts[4];
        int n = ApoManageButtons(st, L, br, acts);
        for (int k = 0; k < n; k++) {
            int act = acts[k];
            bool hov = (st.hoverId == CID_APO_MANAGE && st.hoverIndex == act);
            const wchar_t* label = L"";
            bool primary = false;
            switch (act) {
            case APO_M_TOGGLE:
                label = st.setApoEq ? st.T(L"停用通用输出 EQ", L"Disable generic EQ")
                                    : st.T(L"启用通用输出 EQ", L"Enable generic EQ");
                primary = !st.setApoEq;
                break;
            case APO_M_DEVSEL:
                label = st.T(L"打开 Device Selector", L"Open Device Selector");
                // 当前是 EPOS 输出时不突出（它不走 APO，不该去 Device Selector 里勾它）
                primary = (st.setApoEq && !st.apoHooked && !curEpos);
                break;
            case APO_M_UNINSTALL: label = st.T(L"卸载 Equalizer APO", L"Uninstall Equalizer APO"); break;
            case APO_M_OPENCFG:   label = st.T(L"打开配置目录", L"Open config folder"); break;
            case APO_M_INSTALL:   label = st.T(L"下载并安装", L"Download & install"); primary = true; break;
            case APO_M_OPENPAGE:  label = st.T(L"打开下载页", L"Open download page"); break;
            default:              label = L""; break;
            }
            if (primary) {
                FillRound(g, br[k], (REAL)8, hov ? Color(255, 0x5C, 0xAA, 0xF4) : t.accent);
                TextCenter(g, br[k], label, MakeF(S(12), true), Color(255, 255, 255, 255));
            } else {
                FillRound(g, br[k], (REAL)8, hov ? t.surfaceHi : Color(255, 0x24, 0x29, 0x31));
                StrokeRound(g, br[k], (REAL)8, hov ? t.borderHi : t.border, 1.0f);
                TextCenter(g, br[k], label, MakeF(S(12)), hov ? t.text : t.textDim);
            }
        }
    }

    st.contentHeight = (float)(L.eqpEndY - L.contentTop + S(10));
}

// ---------------- 设置页 ----------------
inline void DrawSettings(Graphics& g, AppState& st) {
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    Layout L = ComputeLayout(st);
    Font fSec = MakeF(S(13), true);

    SectionTitle(g, (REAL)L.contentX, (REAL)(L.setY - L.titleH + S(4)),
                 st.T(L"常规", L"General"), fSec);

    struct Row {
        const wchar_t* zh; const wchar_t* en;
        const wchar_t* hzh; const wchar_t* hen;
        bool val;
    };
    Row rows[11] = {
        { L"开机自动启动", L"Launch at sign-in",
          L"登录 Windows 后自动启动（是否显示窗口由下一项决定）", L"Start automatically after you sign in (window behaviour is set below)",
          st.setAutostart },
        { L"静默启动", L"Silent start",
          L"启动时不显示窗口，只驻留托盘；单击托盘图标打开", L"Start hidden in the tray without showing the window; click the tray icon to open",
          st.setSilentStart },
        { L"关闭按钮收进托盘", L"Close to tray",
          L"关掉窗口后继续在后台工作（托盘右键可退出）", L"Keep running in the background; quit from the tray menu",
          st.setCloseToTray },
        { L"自动切换输出设备", L"Auto-switch output",
          L"耳机连上时自动切成默认播放设备", L"Make the headset the default output when it connects",
          st.setAutoSwitch },
        { L"耳机重连后切回", L"Restore on reconnect",
          L"断线前在用耳机的话，重连后自动切回", L"Switch back after a reconnect if it was in use",
          st.setAutoRestore },
        { L"低电量提醒", L"Low battery alert",
          L"电量 20% 和 10% 各弹一次系统通知", L"One notification at 20% and another at 10%",
          st.setBattAlert },
        { L"按应用自动切预设", L"Per-app presets",
          L"按前台程序自动换 EQ 预设（规则在 profiles.txt）", L"Switch EQ presets by foreground app (see profiles.txt)",
          st.setAppPreset },
        { L"启用全局快捷键", L"Global hotkeys",
          L"关掉后所有组合键都不再注册，不占用系统热键", L"Turn off to release all hotkeys back to Windows",
          st.setHotkeys },
        { L"音量浮层提示", L"Volume overlay",
          L"调音量时在右下角弹出提示；Windows 自带的已够用，可关",
          L"Show a card in the corner when volume changes; Windows already has one",
          st.setVolOsd },
        { L"窗口置顶", L"Always on top",
          L"让窗口压在其他程序上面；默认关，避免挡住全屏游戏和视频",
          L"Keep the window above other apps; off by default so it never covers games or video",
          st.setAlwaysOnTop },
        { L"录音设备自动切换", L"Auto-switch microphone",
          L"耳机在线时把默认录音切到耳机麦；手动选了 NVIDIA Broadcast 等虚拟麦后自动切换会让步",
          L"Use the headset mic as default input while it is on; a manually selected virtual mic (NVIDIA Broadcast) is left alone",
          st.setRecAuto },
    };

    bool values[11] = { st.setAutostart, st.setSilentStart, st.setCloseToTray, st.setAutoSwitch,
                        st.setAutoRestore, st.setBattAlert, st.setAppPreset,
                        st.setHotkeys, st.setVolOsd, st.setAlwaysOnTop, st.setRecAuto };

    for (int k = 0; k < L.setN && k < 11; k++) {
        int ry = L.setY + k * L.setRowH;
        bool hov = (st.hoverId == CID_ACTION && st.actionHint == ACT_SET_TOGGLE &&
                    st.hoverIndex == k);
        if (hov) FillRound(g, RectF((REAL)L.contentX - (REAL)S(6), (REAL)(ry - S(4)),
                                    (REAL)(L.contentW + S(12)), (REAL)(L.setRowH - S(4))),
                           (REAL)6, t.surface);

        Font fName = MakeF(S(13));
        TextLeft(g, (REAL)L.contentX, (REAL)ry, st.T(rows[k].zh, rows[k].en), fName, t.text);
        Font fHint = MakeF(S(11));
        TextLeft(g, (REAL)L.contentX, (REAL)(ry + S(21)),
                 st.T(rows[k].hzh, rows[k].hen), fHint, t.textFaint);

        // 开关：开启时用强调色实底 + 白字，关闭时中性底 + 灰字。
        // 直接用 DrawSeg 的话 selected 只差一个很浅的底色，一眼看不出来。
        {
            REAL sw = (REAL)S(48), sh = (REAL)S(26);
            RectF sr((REAL)(L.contentX + L.contentW) - sw, (REAL)(ry + S(3)), sw, sh);
            bool on = values[k];
            FillRound(g, sr, sh / 2, on ? t.accent : t.surfaceHi);
            // 小圆点
            REAL d2 = sh - (REAL)S(6);
            REAL kx = on ? (sr.X + sw - d2 - (REAL)S(3)) : (sr.X + (REAL)S(3));
            SolidBrush kb(on ? Color(255, 255, 255, 255) : t.textFaint);
            g.FillEllipse(&kb, kx, sr.Y + (REAL)S(3), d2, d2);
            // 文字放在圆点另一侧
            Font fSw = MakeF(S(10), true);
            RectF tr(on ? RectF(sr.X + (REAL)S(4), sr.Y, sw - d2 - (REAL)S(8), sh)
                        : RectF(sr.X + d2 + (REAL)S(6), sr.Y, sw - d2 - (REAL)S(8), sh));
            TextCenter(g, tr, on ? st.T(L"开", L"ON") : st.T(L"关", L"OFF"), fSw,
                       on ? Color(255, 255, 255, 255) : t.textDim);
        }
    }

    // ---- 界面语言：整行列表（比分段控件好点、也好加第三种语言）----
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.setLangTitleY + S(4)),
                 st.T(L"界面语言", L"Language"), fSec);
    {
        const wchar_t* names[2]   = { L"中文", L"English" };
        const wchar_t* subs[2]    = { st.english ? L"Chinese (Simplified)" : L"简体中文界面",
                                      st.english ? L"English interface" : L"英文界面" };
        for (int i = 0; i < 2; i++) {
            int ry = L.setLangY + i * L.setLangRowH;
            RectF r((REAL)L.contentX, (REAL)ry, (REAL)L.contentW, (REAL)(L.setLangRowH - S(2)));
            bool sel = st.english == (i == 1);
            bool hov = (st.hoverId == CID_SET_LANG_ROW && st.hoverIndex == i);
            FillRound(g, r, (REAL)7, sel ? t.accentSoft : (hov ? t.surfaceHi : t.surface));
            if (sel) StrokeRound(g, r, (REAL)7, t.accent, 1.2f);
            TextLeftVC(g, r, names[i], MakeF(S(12)),
                       sel ? t.text : t.textDim, (REAL)S(12));
            TextRightVC(g, r, subs[i], MakeF(S(10)),
                        sel ? t.accent : t.textFaint, (REAL)S(14));
        }
    }

    // ---- 全局快捷键 ----
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.setHkTitleY + S(4)),
                 st.T(L"全局快捷键", L"Global hotkeys"), fSec);
    {
        const wchar_t* names[3] = {
            st.T(L"切换播放设备", L"Cycle playback device"),
            st.T(L"扬声器静音",   L"Mute speakers"),
            st.T(L"循环切换 EQ 预设", L"Cycle EQ presets"),
        };
        Font fName = MakeF(S(12));
        Font fKey  = MakeF(S(11));
        for (int i = 0; i < 3; i++) {
            int ry = L.setHkY + i * L.setHkRowH;
            bool editing = (st.hkEditing == i);

            TextLeftVC(g, RectF((REAL)L.contentX, (REAL)ry,
                                (REAL)(L.hkComboX - L.contentX - S(8)), (REAL)S(28)),
                       names[i], fName, st.setHotkeys ? t.textDim : t.textFaint);

            // 组合键按钮
            RectF cb((REAL)L.hkComboX, (REAL)(ry + S(3)), (REAL)L.hkComboW, (REAL)S(28));
            bool hov = (st.hoverId == CID_HK_EDIT && st.hoverIndex == i);
            Color bgc = editing ? t.accentSoft : (hov ? t.surfaceHi : t.surface);
            FillRound(g, cb, (REAL)7, bgc);
            StrokeRound(g, cb, (REAL)7,
                        editing ? t.accent : (hov ? t.borderHi : t.border),
                        editing ? 1.4f : 1.0f);
            const wchar_t* txt;
            Color tc;
            if (editing) { txt = st.T(L"按下新的组合键…", L"Press new combo…"); tc = t.accent; }
            else if (!st.setHotkeys) { txt = st.T(L"已停用", L"Disabled"); tc = t.textFaint; }
            else if (st.hk[i].text.empty()) { txt = st.T(L"未设置", L"Not set"); tc = t.textFaint; }
            else { txt = st.hk[i].text.c_str(); tc = st.hk[i].ok ? t.text : t.danger; }
            TextCenter(g, cb, txt, fKey, tc);

            // 清除按钮
            RectF clr((REAL)L.hkClearX, (REAL)(ry + S(3)), (REAL)L.hkClearW, (REAL)S(28));
            bool chov = (st.hoverId == CID_HK_CLEAR && st.hoverIndex == i);
            if (chov) FillRound(g, clr, (REAL)7, t.surfaceHi);
            DrawIcon(g, RectF(clr.X + (REAL)S(6), clr.Y + (REAL)S(6),
                              (REAL)S(16), (REAL)S(16)),
                     ICON_CLOSE, chov ? t.danger : t.textFaint);
        }

        // 录制提示 / 错误提示
        int msgY = L.setHkY + 3 * L.setHkRowH + S(2);
        Font fMsg = MakeF(S(10));
        if (st.hkEditing >= 0) {
            TextLeft(g, (REAL)L.contentX, (REAL)msgY,
                     st.T(L"请按下「Ctrl / Alt / Shift + 字母或 F1–F12」，Esc 取消，Backspace 清除",
                          L"Press Ctrl/Alt/Shift + letter or F1–F12. Esc cancels, Backspace clears"),
                     fMsg, t.accent);
        } else if (!st.hkMsg.empty()) {
            TextLeft(g, (REAL)L.contentX, (REAL)msgY, st.hkMsg.c_str(), fMsg, t.warn);
        } else {
            TextLeft(g, (REAL)L.contentX, (REAL)msgY,
                     st.T(L"点组合键即可重新录制；右侧 × 清除该项",
                          L"Click a combo to re-record; × clears it"),
                     fMsg, t.textFaint);
        }
    }

    // ---- 关于 / 状态 ----
    SectionTitle(g, (REAL)L.contentX, (REAL)(L.setInfoTitleY + S(4)),
                 st.T(L"状态", L"Status"), fSec);
    {
        struct KV { const wchar_t* zh; const wchar_t* en; std::wstring v; };
        std::vector<KV> kvs;
        kvs.push_back({ L"后台服务", L"Service",
                        st.pipeReady ? st.T(L"已连接", L"Connected")
                                     : st.T(L"未连接（官方软件可能正在运行）", L"Offline (official app may hold the pipe)") });
        kvs.push_back({ L"耳机", L"Headset",
                        st.selectedDevice >= 0 ? st.T(L"已识别", L"Detected")
                                               : st.T(L"未识别", L"Not detected") });
        kvs.push_back({ L"配置文件", L"Config", L"settings.ini / profiles.txt" });

        Font fL = MakeF(S(12));
        Font fV = MakeF(S(12), true);
        int yy = L.setInfoY;
        for (size_t i = 0; i < kvs.size(); i++) {
            KeyValueRow(g, (REAL)L.contentX, (REAL)yy, (REAL)L.contentW, (REAL)S(30),
                        st.T(kvs[i].zh, kvs[i].en), kvs[i].v, fL, fV, (i % 2) == 0);
            yy += S(30);
        }
        st.contentHeight = (float)(yy - L.contentTop + S(30));
    }
}


// ---------------- 固件页 ----------------
inline void DrawFirmware(Graphics& g, AppState& st) {
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    Layout L = ComputeLayout(st);

    Font fSec = MakeF(S(13), true);
    int y = L.fwY;

    const eposdev::DeviceInfo* dev = nullptr;
    if (st.selectedDevice >= 0 && st.selectedDevice < (int)st.devices.size())
        dev = &st.devices[st.selectedDevice];

    SectionTitle(g, (REAL)L.contentX, (REAL)y, st.T(L"固件版本", L"Firmware versions"), fSec);
    y += L.titleH;

    struct Row { const wchar_t* label; std::wstring value; };
    std::vector<Row> rows;
    if (dev) {
        rows.push_back({ st.T(L"耳机固件", L"Headset firmware"),
                         dev->firmwareVersion.empty() ? L"—" : dev->firmwareVersion });
        rows.push_back({ st.T(L"接收器固件", L"Dongle firmware"),
                         dev->dongleFirmwareVersion.empty() ? L"—" : dev->dongleFirmwareVersion });
        rows.push_back({ st.T(L"序列号", L"Serial number"),
                         dev->serialNumber.empty() ? L"—" : dev->serialNumber });
        rows.push_back({ st.T(L"接收器序列号", L"Dongle serial"),
                         dev->dongleSerialNumber.empty() ? L"—" : dev->dongleSerialNumber });
    } else {
        rows.push_back({ st.T(L"状态", L"Status"), st.T(L"未检测到设备", L"No device") });
    }
    Font fRowL = MakeF(S(12));
    Font fRowV = MakeF(S(12), true);
    for (size_t i = 0; i < rows.size(); i++) {
        KeyValueRow(g, (REAL)L.contentX, (REAL)y, (REAL)L.contentW, (REAL)S(32),
                    rows[i].label, rows[i].value, fRowL, fRowV, (i % 2) == 0);
        y += S(32);
    }
    y += S(m.blockGap);

    // 更新检查
    SectionTitle(g, (REAL)L.contentX, (REAL)y, st.T(L"更新", L"Updates"), fSec);
    y += L.titleH;
    RectF br((REAL)L.contentX, (REAL)y, (REAL)S(180), (REAL)S(m.btnH));
    FillRound(g, br, (REAL)8, t.surface);
    StrokeRound(g, br, (REAL)8, t.border, 1.0f);
    TextCenter(g, br, st.T(L"检查更新", L"Check for updates"), MakeF(S(12)), t.textDim);
    y += S(m.btnH);

    st.contentHeight = (float)(y - L.contentTop + S(24));
}

// ---------------- 主绘制 ----------------
inline void DrawAll(Graphics& g, AppState& st) {
    const Metrics& m = M();
    const int dd = m.dpi;
    auto S2 = [dd](int v) { return MulDiv(v, dd, 96); };
    const Theme& t = eui::T();
    SolidBrush bg(t.bg);
    g.FillRectangle(&bg, 0, 0, m.w, m.h);

    DrawSidebar(g, st);
    DrawTopBar(g, st);

    // 内容区裁剪
    // 注意：MinGW 的 GDI+ 没有 Graphics::GetState()，用 SetClip/ResetClip 配对
    g.SetClip(RectF((REAL)S2(m.navW), (REAL)S2(m.topH),
                    (REAL)(m.w - S2(m.navW)), (REAL)(m.h - S2(m.topH))));
    switch (st.page) {
    case PAGE_OVERVIEW: DrawOverview(g, st); break;
    case PAGE_SOUND:    DrawSound(g, st);    break;
    case PAGE_EQ:       DrawEqPage(g, st);   break;
    case PAGE_MIC:      DrawMic(g, st);      break;
    case PAGE_DEVICES:  DrawDevices(g, st);  break;
    case PAGE_MIXER:    DrawMixer(g, st);    break;
    case PAGE_APPS:     DrawApps(g, st);     break;
    case PAGE_FIRMWARE: DrawFirmware(g, st); break;
    case PAGE_SETTINGS: DrawSettings(g, st); break;
    }
    g.ResetClip();

    // 浮层最后画（要盖在导航栏和内容区之上）
    DrawLangPopup(g, st);
    DrawAppPickPopup(g, st);
    DrawApoModal(g, st);   // 模态卡片：置于所有浮层与页面之上
}

}  // namespace eui2
