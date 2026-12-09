#include "stdafx.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <commctrl.h>
#include "stereo_upmixer_core.h"

// "Stereo Upmixer" DSP: one DSP entry, mode (2.1 / 5.1 / 7.1) selected in its configuration dialog.
// The signal processing lives in stereo_upmixer_core.h. Settings are stored in the DSP preset as a list of floats.

namespace {

struct pdef { const wchar_t * name; const wchar_t * unit; float lo, hi, step, def; int decimals; };

const pdef kParams[] = {
	{ L"Front (L/R) level",   L"dB", -30, 12, 0.5f,   0, 1 },   //  0
	{ L"Center level",        L"dB", -30, 12, 0.5f,   0, 1 },   //  1
	{ L"Side level",          L"dB", -30, 12, 0.5f,   0, 1 },   //  2
	{ L"Rear level",          L"dB", -30, 12, 0.5f,   0, 1 },   //  3
	{ L"Bass (LFE) level",    L"dB", -30, 30, 0.5f,   0, 1 },   //  4
	{ L"Crossover (LFE)",     L"Hz",  40, 300, 5,   100, 0 },   //  5
	{ L"Focus",               L"%",    0, 100, 5,    50, 0 },   //  6
	{ L"Surround amount",     L"%",    0, 100, 5,    60, 0 },   //  7
	{ L"Center focus",        L"%",    0, 100, 5,    50, 0 },   //  8
	{ L"Surround low cut",    L"Hz", 100, 1000, 25,  200, 0 },   //  9
	{ L"Surround high cut",   L"Hz", 2000, 16000, 250, 7000, 0 },// 10
	{ L"Rear share",          L"%",    0, 100, 5,    50, 0 },   // 11
	{ L"Rear delay",          L"ms",   0, 30, 1,     12, 0 },   // 12
	{ nullptr, nullptr, 0, 0, 0, 0, 0 },                          // 13: high-pass checkbox (no slider)
	{ nullptr, nullptr, 0, 0, 0, 0, 0 },                          // 14: mode (no slider)
	{ nullptr, nullptr, 0, 0, 0, 0, 0 },                          // 15: 2.1 padding checkbox (no slider)
	{ L"Side/rear separation", L"%",   0, 100, 5,    50, 0 },   // 16 (added last so older saved presets still load)
	{ L"Bass to center",      L"%",    0, 100, 5,     0, 0 },   // 17 (also appended: adds the low-passed LFE to the center channel, for a shaker on a centre/sub jack)
};
constexpr int kHighpass = 13;                // checkbox, 0 / 1
constexpr int kMode = 14;                    // 0 = 2.1, 1 = 5.1, 2 = 7.1
constexpr int kPad = 15;                     // 2.1 mode only: output as a 5.1 layout, 0 / 1
constexpr int kSep = 16;
constexpr int kFeed = 17;
constexpr int kTotal = 18;
// Order of the sliders in the dialog (preset indices)
constexpr int kRows[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, kSep, 12, kFeed };
constexpr int kNumRows = (int)(sizeof(kRows) / sizeof(kRows[0]));
constexpr float kDefaultMode = 2.0f;         // 7.1; also what presets from before the mode option load as

// Which sliders are used in each mode (bit i = preset index i)
constexpr unsigned kMask71 = ((1u << 13) - 1) | (1u << kSep) | (1u << kFeed);
constexpr unsigned kMask51 = kMask71 & ~((1u << 2) | (1u << 11) | (1u << kSep));   // no side level, rear share or separation
constexpr unsigned kMask21 = (1u << 0) | (1u << 4) | (1u << 5) | (1u << kFeed);   // the feed needs the 5.1 layout in 2.1 mode

unsigned mask_for(int mode) { return mode == 0 ? kMask21 : (mode == 1 ? kMask51 : kMask71); }

float clamp_param(int i, float x) {
	if (i == kHighpass || i == kPad) return x > 0.5f ? 1.0f : 0.0f;
	if (i == kMode) return x < 0.5f ? 0.0f : (x < 1.5f ? 1.0f : 2.0f);
	return x < kParams[i].lo ? kParams[i].lo : (x > kParams[i].hi ? kParams[i].hi : x);
}

void set_defaults(float * v) {
	for (int i = 0; i < kTotal; ++i) if (kParams[i].name) v[i] = kParams[i].def;
	v[kHighpass] = 0.0f; v[kMode] = kDefaultMode; v[kPad] = 0.0f;
}

void make_preset(const float * v, const GUID & guid, dsp_preset & out) {
	dsp_preset_builder b;
	for (int i = 0; i < kTotal; ++i) b << clamp_param(i, v[i]);
	b.finish(guid, out);
}

void parse_preset(const dsp_preset & in, float * v) {
	set_defaults(v);   // anything missing from the preset keeps its default
	try {
		dsp_preset_parser p(in);
		for (int i = 0; i < kTotal; ++i) { float x; p >> x; v[i] = clamp_param(i, x); }
	} catch (exception_io_data const &) {}
}

stereo_upmixer::params to_params(const float * v) {
	stereo_upmixer::params p;
	p.frontDb = v[0]; p.centerDb = v[1]; p.sideDb = v[2]; p.rearDb = v[3]; p.lfeDb = v[4];
	p.crossHz = v[5]; p.focus = v[6]; p.surroundAmt = v[7]; p.centerFocus = v[8];
	p.lowCutHz = v[9]; p.highCutHz = v[10]; p.rearShare = v[11]; p.rearDelayMs = v[12];
	p.separation = v[kSep];
	p.bassFeed = v[kFeed];
	p.highpass = v[kHighpass] > 0.5f;
	p.mode = (int)v[kMode];
	p.pad51 = v[kPad] > 0.5f;
	return p;
}

const GUID kGuid = { 0x5b1f3a20, 0x7c2d, 0x4e8a, { 0x9a, 0x11, 0x33, 0x5e, 0x8d, 0x42, 0x7b, 0x03 } };

// ---------------- settings dialog (built in code, no .rc / WTL) ----------------
enum { ID_SLIDER0 = 2000, ID_LABEL0 = 3000, ID_VALUE0 = 3500, ID_HP = 4000, ID_RESET = 4001, ID_MODE = 4002, ID_PAD = 4003, ID_MODELABEL = 4004 };

struct dlg_ctx { dsp_preset_edit_callback * cb; float v[kTotal]; };

// Dialog layout, in dialog units (they scale with the dialog font and the display DPI). Two columns like the Equalizer APO panel:
// name | slider | value. kCols gives the preset index of each row (kRowMode / kRowHighpass = the Mode drop-down / High-pass check box).
constexpr int kRowMode = -1, kRowHighpass = -2, kRowNone = -3;
constexpr int kCols[2][9] = {
	{ kRowMode, 0, 1, 2, 3, 4, 5, kRowHighpass, kFeed },     // left: mode, levels, crossover, high-pass, bass to center
	{ 6, 7, 8, 9, 10, 11, kSep, 12, kRowNone },              // right: how the surrounds are made
};
constexpr int kMargin = 8, kRowH = 14, kNameW = 68, kSliderW = 90, kValueW = 34, kGap = 4, kColGap = 12;
constexpr int kColW = kNameW + kGap + kSliderW + kGap + kValueW;
constexpr int kClientW = kMargin * 2 + kColW * 2 + kColGap;
constexpr int kPadY = kMargin + 9 * kRowH + 6;                // "2.1 mode: 5.1 layout" check box
constexpr int kBtnY = kPadY + 10 + 8;                         // Reset / OK / Cancel
constexpr int kClientH = kBtnY + 14 + kMargin;

int steps_of(int i) { return (int)std::lround((kParams[i].hi - kParams[i].lo) / kParams[i].step); }
int pos_of(int i, float v) { return (int)std::lround((clamp_param(i, v) - kParams[i].lo) / kParams[i].step); }
float val_of(int i, int pos) { return kParams[i].lo + pos * kParams[i].step; }

void update_label(HWND dlg, const dlg_ctx * c, int i) {
	const wchar_t * name = kParams[i].name;
	if (i == 3 && (int)c->v[kMode] == 1) name = L"Surround level";   // in 5.1 the back pair is the surround pair
	SetDlgItemTextW(dlg, ID_LABEL0 + i, name);
	wchar_t buf[48];
	swprintf_s(buf, L"%.*f %s", kParams[i].decimals, (double)c->v[i], kParams[i].unit);
	SetDlgItemTextW(dlg, ID_VALUE0 + i, buf);
}

void apply_mode_state(HWND dlg, const dlg_ctx * c) {
	const int mode = (int)c->v[kMode];
	const unsigned mask = mask_for(mode);
	for (int r = 0; r < kNumRows; ++r) {
		const int i = kRows[r];
		const BOOL en = (mask >> i) & 1u ? TRUE : FALSE;
		EnableWindow(GetDlgItem(dlg, ID_SLIDER0 + i), en);
		EnableWindow(GetDlgItem(dlg, ID_LABEL0 + i), en);
		EnableWindow(GetDlgItem(dlg, ID_VALUE0 + i), en);
		update_label(dlg, c, i);
	}
	EnableWindow(GetDlgItem(dlg, ID_PAD), mode == 0 ? TRUE : FALSE);
}

void push_change(dlg_ctx * c) {
	dsp_preset_impl p; make_preset(c->v, kGuid, p);
	c->cb->on_preset_changed(p);
}

INT_PTR CALLBACK dlg_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
	dlg_ctx * c = (dlg_ctx *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
	switch (msg) {
	case WM_INITDIALOG: {
		c = (dlg_ctx *)lp;
		SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)c);
		INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_BAR_CLASSES };
		InitCommonControlsEx(&icc);

		auto place = [&](int x, int y, int w, int h) { RECT r = { x, y, x + w, y + h }; MapDialogRect(hwnd, &r); return r; };
		HFONT font = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);       // the dialog's own font, so sizes and text match
		if (!font) font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
		auto make = [&](const wchar_t * cls, const wchar_t * text, DWORD style, RECT r, int id) {
			HWND h = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, r.left, r.top, r.right - r.left, r.bottom - r.top,
				hwnd, (HMENU)(INT_PTR)id, core_api::get_my_instance(), nullptr);
			SendMessageW(h, WM_SETFONT, (WPARAM)font, TRUE);
			return h;
		};
		for (int col = 0; col < 2; ++col) {
			const int x = kMargin + col * (kColW + kColGap);
			for (int row = 0; row < 9; ++row) {
				const int i = kCols[col][row];
				if (i == kRowNone) continue;
				const int y = kMargin + row * kRowH;
				const int sx = x + kNameW + kGap;
				if (i == kRowMode) {
					make(L"STATIC", L"Mode", SS_LEFT, place(x, y + 2, kNameW, 10), ID_MODELABEL);
					HWND combo = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, place(sx, y - 1, 56, 60), ID_MODE);
					SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)L"2.1");
					SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)L"5.1");
					SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)L"7.1");
					SendMessageW(combo, CB_SETCURSEL, (WPARAM)(int)c->v[kMode], 0);
				} else if (i == kRowHighpass) {
					make(L"BUTTON", L"High-pass L/R at the crossover (avoids doubled bass)", BS_AUTOCHECKBOX | WS_TABSTOP, place(x, y, kColW, 10), ID_HP);
					CheckDlgButton(hwnd, ID_HP, c->v[kHighpass] > 0.5f ? BST_CHECKED : BST_UNCHECKED);
				} else {
					make(L"STATIC", L"", SS_LEFT, place(x, y + 2, kNameW, 10), ID_LABEL0 + i);
					HWND sl = make(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, place(sx, y, kSliderW, 12), ID_SLIDER0 + i);
					SendMessageW(sl, TBM_SETRANGE, TRUE, MAKELPARAM(0, steps_of(i)));
					SendMessageW(sl, TBM_SETPAGESIZE, 0, 4);
					SendMessageW(sl, TBM_SETPOS, TRUE, pos_of(i, c->v[i]));
					make(L"STATIC", L"", SS_LEFT, place(sx + kSliderW + kGap, y + 2, kValueW, 10), ID_VALUE0 + i);
				}
			}
		}
		make(L"BUTTON", L"2.1 mode: output in a 5.1 layout (for devices that reject 3 channels)", BS_AUTOCHECKBOX | WS_TABSTOP,
			place(kMargin, kPadY, kClientW - kMargin * 2, 10), ID_PAD);
		CheckDlgButton(hwnd, ID_PAD, c->v[kPad] > 0.5f ? BST_CHECKED : BST_UNCHECKED);
		make(L"BUTTON", L"Reset", BS_PUSHBUTTON | WS_TABSTOP, place(kMargin, kBtnY, 40, 14), ID_RESET);
		make(L"BUTTON", L"OK", BS_DEFPUSHBUTTON | WS_TABSTOP, place(kClientW - kMargin - 46 - 4 - 46, kBtnY, 46, 14), IDOK);
		make(L"BUTTON", L"Cancel", BS_PUSHBUTTON | WS_TABSTOP, place(kClientW - kMargin - 46, kBtnY, 46, 14), IDCANCEL);

		// Keep the whole window on the screen (nearest monitor's work area), so nothing is cut off at the bottom or right.
		{
			RECT wr; GetWindowRect(hwnd, &wr);
			MONITORINFO mi = { sizeof(mi) };
			if (GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi)) {
				const int w = wr.right - wr.left, h = wr.bottom - wr.top;
				int x = wr.left, y = wr.top;
				if (x + w > mi.rcWork.right) x = mi.rcWork.right - w;
				if (y + h > mi.rcWork.bottom) y = mi.rcWork.bottom - h;
				if (x < mi.rcWork.left) x = mi.rcWork.left;
				if (y < mi.rcWork.top) y = mi.rcWork.top;
				SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
			}
		}
		apply_mode_state(hwnd, c);
		return TRUE;
	}
	case WM_HSCROLL:
		if (c) {
			const HWND h = (HWND)lp;
			const int i = GetDlgCtrlID(h) - ID_SLIDER0;
			if (i >= 0 && i < kTotal && kParams[i].name) {
				c->v[i] = clamp_param(i, val_of(i, (int)SendMessageW(h, TBM_GETPOS, 0, 0)));
				update_label(hwnd, c, i);
				push_change(c);
			}
		}
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wp)) {
		case ID_MODE:
			if (c && HIWORD(wp) == CBN_SELCHANGE) {
				const LRESULT sel = SendDlgItemMessageW(hwnd, ID_MODE, CB_GETCURSEL, 0, 0);
				if (sel >= 0 && sel <= 2) { c->v[kMode] = (float)sel; apply_mode_state(hwnd, c); push_change(c); }
			}
			return TRUE;
		case ID_RESET:
			if (c) {
				const float mode = c->v[kMode];              // Reset keeps the selected mode
				set_defaults(c->v); c->v[kMode] = mode;
				for (int r = 0; r < kNumRows; ++r) SendDlgItemMessageW(hwnd, ID_SLIDER0 + kRows[r], TBM_SETPOS, TRUE, pos_of(kRows[r], c->v[kRows[r]]));
				CheckDlgButton(hwnd, ID_HP, BST_UNCHECKED);
				CheckDlgButton(hwnd, ID_PAD, BST_UNCHECKED);
				apply_mode_state(hwnd, c);
				push_change(c);
			}
			return TRUE;
		case ID_HP:
			if (c && HIWORD(wp) == BN_CLICKED) {
				c->v[kHighpass] = IsDlgButtonChecked(hwnd, ID_HP) == BST_CHECKED ? 1.0f : 0.0f;
				push_change(c);
			}
			return TRUE;
		case ID_PAD:
			if (c && HIWORD(wp) == BN_CLICKED) {
				c->v[kPad] = IsDlgButtonChecked(hwnd, ID_PAD) == BST_CHECKED ? 1.0f : 0.0f;
				push_change(c);
			}
			return TRUE;
		case IDOK: case IDCANCEL:
			EndDialog(hwnd, LOWORD(wp));
			return TRUE;
		}
		break;
	}
	return FALSE;
}

void run_config(const dsp_preset & data, HWND parent, dsp_preset_edit_callback & callback) {
	// In-memory DLGTEMPLATE with no controls; the controls are created in WM_INITDIALOG.
	std::vector<WORD> t;
	auto w16 = [&](WORD v) { t.push_back(v); };
	auto w32 = [&](DWORD v) { t.push_back((WORD)(v & 0xFFFF)); t.push_back((WORD)(v >> 16)); };
	w32(DS_MODALFRAME | DS_CENTER | DS_SETFONT | WS_POPUP | WS_CAPTION | WS_SYSMENU);
	w32(0);
	w16(0);
	w16(0); w16(0); w16(kClientW); w16(kClientH);   // x, y, cx, cy in dialog units (client area)
	w16(0); w16(0);
	for (const wchar_t * p = L"Stereo Upmixer"; ; ++p) { w16((WORD)*p); if (!*p) break; }
	w16(9);
	for (const wchar_t * p = L"Segoe UI"; ; ++p) { w16((WORD)*p); if (!*p) break; }

	dlg_ctx ctx; ctx.cb = &callback; parse_preset(data, ctx.v);
	const INT_PTR r = DialogBoxIndirectParamW(core_api::get_my_instance(), (LPCDLGTEMPLATEW)t.data(), parent, dlg_proc, (LPARAM)&ctx);
	if (r != IDOK) callback.on_preset_changed(data);   // cancelled: restore the preset we were given
}

// ---------------- the DSP ----------------
class dsp_stereo_upmixer : public dsp_impl_base {
public:
	dsp_stereo_upmixer(const dsp_preset & in) { parse_preset(in, m_v); }

	static GUID g_get_guid() { return kGuid; }
	static void g_get_name(pfc::string_base & out) { out = "Stereo Upmixer"; }
	static bool g_get_default_preset(dsp_preset & out) { float v[kTotal]; set_defaults(v); make_preset(v, kGuid, out); return true; }
	static bool g_have_config_popup() { return true; }
	static void g_show_config_popup(const dsp_preset & data, HWND parent, dsp_preset_edit_callback & callback) { run_config(data, parent, callback); }

	bool on_chunk(audio_chunk * chunk, abort_callback &) override {
		if (chunk->get_channel_config() != audio_chunk::channel_config_stereo) return true;   // pass through anything else
		const unsigned fs = chunk->get_sample_rate();
		if (fs != m_fs) { m_fs = fs; m_core.configure(to_params(m_v), (double)fs); }
		const size_t n = chunk->get_sample_count();
		const unsigned nch = (unsigned)m_core.out_channels();
		m_buf.resize(n * nch);
		m_core.process(chunk->get_data(), n, m_buf.data());
		chunk->set_data(m_buf.data(), n, nch, fs, config_for());
		return true;
	}

	void on_endofplayback(abort_callback &) override {
		if (!m_fs || m_core.latency_samples() == 0) return;
		// push silence through so the audio still held in the delay lines is not cut off
		const size_t n = (size_t)m_core.latency_samples();
		const unsigned nch = (unsigned)m_core.out_channels();
		std::vector<audio_sample> zeros(n * 2, (audio_sample)0), tail(n * nch);
		m_core.process(zeros.data(), n, tail.data());
		audio_chunk * c = insert_chunk(n * nch);
		c->set_data(tail.data(), n, nch, m_fs, config_for());
		m_core.reset();
	}
	void on_endoftrack(abort_callback &) override {}
	void flush() override { if (m_fs) m_core.reset(); }
	double get_latency() override { return m_fs ? (double)m_core.latency_samples() / (double)m_fs : 0.0; }
	bool need_track_change_mark() override { return false; }

private:
	unsigned config_for() const {
		switch ((int)m_v[kMode]) {
		case 0:  return m_v[kPad] > 0.5f ? audio_chunk::channel_config_5point1 : audio_chunk::channel_config_2point1;
		case 1:  return audio_chunk::channel_config_5point1;
		default: return audio_chunk::channel_config_7point1;
		}
	}
	float m_v[kTotal];
	unsigned m_fs = 0;
	stereo_upmixer::core m_core;
	std::vector<audio_sample> m_buf;
};

dsp_factory_t<dsp_stereo_upmixer> g_factory;

} // namespace
