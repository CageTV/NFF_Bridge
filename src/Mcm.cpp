/*
 * NFF Bridge
 * Copyright (c) 2026 CageTV
 *
 * Released under the GNU General Public License, version 3 or later; see LICENSE.
 */
#include "PCH.h"
#include "Mcm.h"
#include "Bridge.h"
#include "Lang.h"

#include <nlohmann/json.hpp>

#include "SKSEMenuFramework.h"

#undef GetObject  // the Windows macro hides the Papyrus Variable::GetObject

namespace Mcm
{
	namespace
	{
		using namespace ImGuiMCP;
		using json = nlohmann::json;

		constexpr auto kNff = "nwsFollowerFramework.esp";

		// ---- table: the page builders as statement trees (from tools/gen_mcm_table.py) + NFF's string arrays + NFF's own labels
		struct Row
		{
			bool        header{ false };
			bool        chrome{ false };       // the value is this mod's own text (On, Off, not set ...): translated when drawn
			bool        labelChrome{ false };  // same for the label
			std::string label, value;
			bool        disabled{ false };
			std::string id, kind, fmt;  // id = NFF's option id ("IDOptActivity[20]"); kind = toggle / slider / ...
			bool        hasNum{ false };
			double      num{ 0 };
		};
		struct Page
		{
			std::string      name;
			json             program;
			std::vector<Row> rows;
		};
		std::vector<Page>                            g_pages;
		std::unordered_map<std::string, std::vector<std::string>> g_arrays;
		std::unordered_map<std::string, std::string> g_text;
		std::unordered_map<std::string, json>        g_actions;  // option id -> plain toggle/slider action (tools/gen_mcm_actions.py)
		std::atomic<bool>                            g_allowEdit{ true };
		std::string                                  g_editId;   // the slider being dragged (the ~1 s refresh must not snap it back)
		float                                        g_editVal{ 0 };
		std::mutex                                   g_lock;
		std::atomic<int>                             g_viewed{ -100 };
		std::atomic<int>                             g_ticks{ 0 };
		bool                                         g_loaded = false;

		// ---- values of the interpreter
		struct Val
		{
			enum Kind { Unknown, Num, Str, Obj } k{ Unknown };
			double                                    n{ 0 };
			std::string                               s;
			RE::BSTSmartPointer<RE::BSScript::Object> o;
		};
		Val Number(double n) { Val v; v.k = Val::Num; v.n = n; return v; }
		Val Text(std::string s) { Val v; v.k = Val::Str; v.s = std::move(s); return v; }

		struct ObjRef
		{
			RE::FormID  quest;
			const char* script;
		};
		// the script objects the MCM reads from (quest + script attached to it)
		const std::unordered_map<std::string, ObjRef> kObjects = {
			{ "controlScript", { 0x00434F, "nwsFollowerControllerScript" } },
			{ "varScript", { 0x23CBC0, "nwsFollowerVariableScript" } },
			{ "boxScript", { 0x179283, "nwsFollowerSandboxScript" } },
		};
		const ObjRef kSelf{ 0x034A76, "nwsFollowerMCMScript" };  // the MCM's own quest script: its member variables (mTrackingOn, baseDmg, ...)

		RE::BSTSmartPointer<RE::BSScript::Object> FindScript(const ObjRef& r)
		{
			RE::BSTSmartPointer<RE::BSScript::Object> obj;
			auto*                                     dh = RE::TESDataHandler::GetSingleton();
			auto*                                     quest = dh ? dh->LookupForm<RE::TESQuest>(r.quest, kNff) : nullptr;
			auto*                                     vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			auto*                                     policy = vm ? vm->GetObjectHandlePolicy() : nullptr;
			if (!quest || !policy) {
				return obj;
			}
			const auto handle = policy->GetHandleForObject(static_cast<std::uint32_t>(quest->GetFormType()), quest);
			vm->FindBoundObject(handle, r.script, obj);
			return obj;
		}

		struct Ctx
		{
			std::unordered_map<std::string, Val>                                      locals;
			std::unordered_map<std::string, RE::BSTSmartPointer<RE::BSScript::Object>> objects;
			RE::BSTSmartPointer<RE::BSScript::Object>                                  self;
			RE::BSScript::Internal::VirtualMachine*                                    vm{ nullptr };
			RE::BSScript::IObjectHandlePolicy*                                         policy{ nullptr };
			std::vector<Row>*                                                          rows{ nullptr };
			std::string                                                                lastHeader;
		};

		Val FromVariable(Ctx&, RE::BSScript::Variable* var)
		{
			if (!var) {
				return {};
			}
			if (var->IsBool()) {
				return Number(var->GetBool() ? 1 : 0);
			}
			if (var->IsInt()) {
				return Number(var->GetSInt());
			}
			if (var->IsFloat()) {
				return Number(var->GetFloat());
			}
			if (var->IsString()) {
				return Text(std::string(var->GetString()));
			}
			if (var->IsObject()) {
				Val v;
				v.o = var->GetObject();
				v.k = v.o ? Val::Obj : Val::Unknown;
				return v;
			}
			return {};
		}

		std::mutex  g_textLock;
		std::string g_textLang;  // the language code the NFF labels in g_text were loaded for

		std::string Translate(const std::string& s)
		{
			if (!s.empty() && s[0] == '$') {
				std::lock_guard tl(g_textLock);
				const auto it = g_text.find(s);
				return it == g_text.end() ? s : it->second;
			}
			return s;
		}

		std::string StripTags(std::string s)
		{
			std::string out;
			bool        in = false;
			for (char c : s) {
				if (c == '<') {
					in = true;
				} else if (c == '>') {
					in = false;
				} else if (!in) {
					out += c;
				}
			}
			return out;
		}

		Val Eval(const json& e, Ctx& c);

		Val EvalProp(Val base, const std::string& name, Ctx& c)
		{
			if (base.k != Val::Obj || !base.o) {
				return {};
			}
			if (auto* v = base.o->GetProperty(name)) {
				return FromVariable(c, v);
			}
			if (auto* v = base.o->GetVariable(name)) {
				return FromVariable(c, v);
			}
			return {};
		}

		Val EvalVar(const std::string& name, Ctx& c)
		{
			if (const auto it = c.locals.find(name); it != c.locals.end()) {
				return it->second;
			}
			if (const auto it = c.objects.find(name); it != c.objects.end()) {
				Val v;
				v.k = Val::Obj;
				v.o = it->second;
				return v;
			}
			if (c.self) {
				Val v;
				v.k = Val::Obj;
				v.o = c.self;
				return EvalProp(v, name, c);
			}
			return {};
		}

		Val Eval(const json& e, Ctx& c)
		{
			if (!e.is_array() || e.empty()) {
				return {};
			}
			const std::string op = e[0].get<std::string>();
			if (op == "num") {
				return Number(e[1].get<double>());
			}
			if (op == "str") {
				return Text(e[1].get<std::string>());
			}
			if (op == "var") {
				return EvalVar(e[1].get<std::string>(), c);
			}
			if (op == "prop") {
				return EvalProp(Eval(e[1], c), e[2].get<std::string>(), c);
			}
			if (op == "call") {
				const auto name = e[2].get<std::string>();
				if (name == "GetValue" && e[3].empty()) {
					const auto b = Eval(e[1], c);
					if (b.k == Val::Obj && b.o && c.policy) {
						auto* form = c.policy->GetObjectForHandle(RE::FormType::Global, b.o->GetHandle());
						if (auto* g = form ? form->As<RE::TESGlobal>() : nullptr) {
							return Number(g->value);
						}
					}
				}
				return {};
			}
			if (op == "idx") {
				if (e[1].is_array() && e[1][0] == "var") {
					const auto it = g_arrays.find(e[1][1].get<std::string>());
					const auto i = Eval(e[2], c);
					if (it != g_arrays.end() && i.k == Val::Num) {
						const auto n = static_cast<long long>(i.n);
						if (n >= 0 && n < static_cast<long long>(it->second.size())) {
							return Text(Translate(it->second[n]));
						}
					}
				}
				return {};
			}
			if (op == "as") {
				auto v = Eval(e[1], c);
				const auto t = e[2].get<std::string>();
				if (v.k == Val::Num) {
					if (t == "int") {
						v.n = std::trunc(v.n);
					} else if (t == "bool") {
						v.n = v.n != 0 ? 1 : 0;
					}
				}
				return v;
			}
			if (op == "not") {
				const auto v = Eval(e[1], c);
				return v.k == Val::Num ? Number(v.n == 0 ? 1 : 0) : Val{};
			}
			if (op == "neg") {
				const auto v = Eval(e[1], c);
				return v.k == Val::Num ? Number(-v.n) : Val{};
			}
			if (op == "bin") {
				const auto o = e[1].get<std::string>();
				const auto a = Eval(e[2], c);
				// short-circuit with a known left side
				if (o == "&&" && a.k == Val::Num && a.n == 0) {
					return Number(0);
				}
				if (o == "||" && a.k == Val::Num && a.n != 0) {
					return Number(1);
				}
				const auto b = Eval(e[3], c);
				if (o == "+" && (a.k == Val::Str || b.k == Val::Str) && a.k != Val::Unknown && b.k != Val::Unknown) {
					const auto str = [](const Val& v) { return v.k == Val::Str ? v.s : std::format("{}", v.n); };
					return Text(str(a) + str(b));
				}
				if (a.k != Val::Num || b.k != Val::Num) {
					return {};
				}
				if (o == "+") return Number(a.n + b.n);
				if (o == "-") return Number(a.n - b.n);
				if (o == "*") return Number(a.n * b.n);
				if (o == "/") return b.n == 0 ? Val{} : Number(a.n / b.n);
				if (o == "==") return Number(a.n == b.n);
				if (o == "!=") return Number(a.n != b.n);
				if (o == "<") return Number(a.n < b.n);
				if (o == ">") return Number(a.n > b.n);
				if (o == "<=") return Number(a.n <= b.n);
				if (o == ">=") return Number(a.n >= b.n);
				if (o == "&&") return Number(a.n != 0 && b.n != 0);
				if (o == "||") return Number(a.n != 0 || b.n != 0);
			}
			return {};
		}

		std::string Num(double v, int decimals) { return std::format("{:.{}f}", v, decimals); }

		// "{1} seconds" -> "2.5 seconds"
		std::string Format(const std::string& fmt, double v)
		{
			const auto open = fmt.find('{');
			const auto close = fmt.find('}');
			if (open == std::string::npos || close == std::string::npos || close < open) {
				return Num(v, 1);
			}
			const int decimals = std::clamp(std::atoi(fmt.substr(open + 1, close - open - 1).c_str()), 0, 4);
			return fmt.substr(0, open) + Num(v, decimals) + fmt.substr(close + 1);
		}

		void AssignedNames(const json& stmts, std::set<std::string>& out)
		{
			for (const auto& s : stmts) {
				if (s["t"] == "set") {
					out.insert(s["name"].get<std::string>());
				} else if (s["t"] == "if") {
					for (const auto& b : s["branches"]) {
						AssignedNames(b["body"], out);
					}
					AssignedNames(s["else"], out);
				}
			}
		}

		void Exec(const json& stmts, Ctx& c)
		{
			for (const auto& s : stmts) {
				const auto t = s["t"].get<std::string>();
				if (t == "set") {
					c.locals[s["name"].get<std::string>()] = Eval(s["expr"], c);
				} else if (t == "if") {
					bool decided = false, unknown = false;
					for (const auto& b : s["branches"]) {
						const auto cond = Eval(b["cond"], c);
						if (cond.k != Val::Num) {
							unknown = true;
							break;
						}
						if (cond.n != 0) {
							Exec(b["body"], c);
							decided = true;
							break;
						}
					}
					if (unknown) {
						// the condition is not known: what the branches would set is unknown, and their options are left out
						std::set<std::string> names;
						for (const auto& b : s["branches"]) {
							AssignedNames(b["body"], names);
						}
						AssignedNames(s["else"], names);
						for (const auto& n : names) {
							c.locals[n] = Val{};
						}
					} else if (!decided) {
						Exec(s["else"], c);
					}
				} else if (t == "opt") {
					const auto kind = s["kind"].get<std::string>();
					const auto& args = s["args"];
					if (kind == "empty") {
						continue;
					}
					Row r;
					if (kind == "header") {
						const auto h = args.empty() ? Val{} : Eval(args[0], c);
						r.header = true;
						r.label = h.k == Val::Str ? Translate(StripTags(h.s)) : "";
						if (!r.label.empty() && r.label[0] == '$') {
							r.label = Translate(r.label);
						}
						c.rows->push_back(r);
						continue;
					}
					const auto label = args.empty() ? Val{} : Eval(args[0], c);
					r.label = label.k == Val::Str ? Translate(label.s) : "(depends on the game)";
					r.labelChrome = label.k != Val::Str;
					const auto val = args.size() > 1 ? Eval(args[1], c) : Val{};
					r.kind = kind;
					if (s.contains("id") && s["id"].is_string()) {
						r.id = s["id"].get<std::string>();
					}
					if (val.k == Val::Num) {
						r.hasNum = true;
						r.num = val.n;
					}
					if (kind == "slider" && args.size() > 2 && args[2].is_array() && args[2][0] == "str") {
						r.fmt = args[2][1].get<std::string>();
					}
					const std::size_t disIdx = kind == "slider" ? 3 : 2;
					if (args.size() > disIdx) {
						const auto d = Eval(args[disIdx], c);
						r.disabled = d.k == Val::Num && d.n != 0;
					}
					if (kind == "text" && val.k == Val::Unknown) {
						r.value = "(shown by NFF's menu)";
						r.chrome = true;
					} else if (val.k == Val::Unknown) {
						r.value = "(NFF computes this one)";
						r.chrome = true;
					} else if (val.k == Val::Str) {
						r.value = Translate(val.s);
					} else if (val.k == Val::Num) {
						if (kind == "toggle") {
							r.value = val.n != 0 ? "On" : "Off";
							r.chrome = true;
						} else if (kind == "slider") {
							r.value = Format(args.size() > 2 && args[2].is_array() && args[2][0] == "str" ? args[2][1].get<std::string>() : "{1}", val.n);
						} else if (kind == "keymap") {
							r.value = val.n <= 0 ? "not set" : "key " + std::to_string(static_cast<int>(val.n));
							r.chrome = true;
						} else {
							r.value = Num(val.n, 2);
						}
					} else {
						r.value = "(object)";
						r.chrome = true;
					}
					c.rows->push_back(r);
				}
			}
		}

		// game thread
		void RunPage(Page& page)
		{
			Ctx c;
			c.vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			c.policy = c.vm ? c.vm->GetObjectHandlePolicy() : nullptr;
			if (!c.vm || !c.policy) {
				return;
			}
			for (const auto& [name, ref] : kObjects) {
				c.objects[name] = FindScript(ref);
			}
			c.self = FindScript(kSelf);
			std::vector<Row> rows;
			c.rows = &rows;
			Exec(page.program, c);
			std::lock_guard lk(g_lock);
			page.rows = std::move(rows);
		}

		std::string Narrow(const std::wstring& w)
		{
			if (w.empty()) {
				return {};
			}
			const int   n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
			std::string s(n, '\0');
			WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
			return s;
		}

		// NFF ships its own labels in several languages (Data/Interface/Translations/nwsFollowerFramework_<language>.txt). The pages read NFF's English file
		// first and then the file of the language chosen for this mod, so a text NFF has not translated stays English. Nothing of NFF's text is copied into this mod.
		const char* NffLanguageName(const std::string& a_code)
		{
			static const std::pair<const char*, const char*> kFiles[] = { { "de", "german" }, { "fr", "french" }, { "es", "spanish" }, { "it", "italian" }, { "pl", "polish" },
				{ "ru", "russian" }, { "cs", "czech" }, { "ja", "japanese" }, { "ko", "korean" }, { "zh", "chinese" } };
			for (const auto& [code, name] : kFiles) {
				if (a_code == code) {
					return name;
				}
			}
			return "english";
		}

		void ReadNffFile(const std::string& a_name, std::unordered_map<std::string, std::string>& a_out)
		{
			std::ifstream in("Data/Interface/Translations/nwsFollowerFramework_" + a_name + ".txt", std::ios::binary);
			if (!in) {
				return;
			}
			std::string raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
			if (raw.size() < 4 || static_cast<unsigned char>(raw[0]) != 0xFF || static_cast<unsigned char>(raw[1]) != 0xFE) {
				return;
			}
			std::wstring       w(reinterpret_cast<const wchar_t*>(raw.data() + 2), (raw.size() - 2) / 2);
			std::istringstream ss(Narrow(w));
			std::string        line;
			while (std::getline(ss, line)) {
				if (!line.empty() && line.back() == '\r') {
					line.pop_back();
				}
				const auto tab = line.find('\t');
				if (line.size() > 1 && line[0] == '$' && tab != std::string::npos) {
					a_out[line.substr(0, tab)] = line.substr(tab + 1);
				}
			}
		}

		void LoadTranslation(const std::string& code)
		{
			const std::string                            name = NffLanguageName(code);
			std::unordered_map<std::string, std::string> text;
			ReadNffFile("english", text);
			if (name != "english") {
				ReadNffFile(name, text);
			}
			if (text.empty()) {
				SKSE::log::warn("NFF's translation files were not found: labels show their keys");
			}
			{
				std::lock_guard tl(g_textLock);
				g_text = std::move(text);
				g_textLang = code;
			}
			SKSE::log::info("NFF labels loaded: {} ({} of NFF)", g_text.size(), name);
		}

		// ---- stage 1: apply a plain toggle / slider change (only options tools/gen_mcm_actions.py proved side-effect free)
		bool WriteVariable(RE::BSScript::Variable* var, double v)
		{
			if (!var) {
				return false;
			}
			if (var->IsBool()) {
				var->SetBool(v != 0);
			} else if (var->IsInt()) {
				var->SetSInt(static_cast<std::int32_t>(v));
			} else if (var->IsFloat()) {
				var->SetFloat(static_cast<float>(v));
			} else {
				return false;
			}
			return true;
		}

		// game thread
		bool ApplyNow(const std::string& id, double v)
		{
			const auto it = g_actions.find(id);
			if (it == g_actions.end()) {
				return false;
			}
			const auto& a = it->second;
			const auto  act = a["act"].get<std::string>();
			const auto  objName = a["object"].get<std::string>();
			const auto  name = a["name"].get<std::string>();
			if (a["type"] == "slider") {
				v = std::clamp(v, a["min"].get<double>(), a["max"].get<double>());
				if (act == "set" && a.value("int", false)) {
					v = std::trunc(v);
				}
			} else {
				v = v != 0 ? 1 : 0;
			}
			const auto ref = objName == "mcmScr" ? kSelf : (kObjects.contains(objName) ? kObjects.at(objName) : ObjRef{ 0, nullptr });
			if (!ref.script) {
				return false;
			}
			const auto obj = FindScript(ref);
			if (!obj) {
				SKSE::log::warn("edit {}: script {} not found", id, objName);
				return false;
			}
			auto* var = obj->GetProperty(name);
			if (!var) {
				var = obj->GetVariable(name);
			}
			if (!var) {
				SKSE::log::warn("edit {}: {}.{} not found", id, objName, name);
				return false;
			}
			bool ok = false;
			if (act == "flip" || act == "set") {
				ok = WriteVariable(var, v);
			} else if (act == "flipGlobal" || act == "setGlobal") {
				auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
				auto* policy = vm ? vm->GetObjectHandlePolicy() : nullptr;
				if (policy && var->IsObject() && var->GetObject()) {
					auto* form = policy->GetObjectForHandle(RE::FormType::Global, var->GetObject()->GetHandle());
					if (auto* g = form ? form->As<RE::TESGlobal>() : nullptr) {
						g->value = static_cast<float>(v);
						ok = true;
					}
				}
			}
			SKSE::log::info("edit {} ({}.{}) = {} : {}", id, objName, name, v, ok ? "applied" : "FAILED");
			return ok;
		}

		void Apply(std::string id, double v)
		{
			SKSE::GetTaskInterface()->AddTask([id = std::move(id), v] {
				ApplyNow(id, v);
				for (auto& p : g_pages) {
					RunPage(p);
				}
			});
		}

		// "{1} seconds" -> the same with the unit word of the chosen language ("{1} Sekunden"); the {n} hole is kept
		std::string TranslateUnits(const std::string& fmt)
		{
			const auto open = fmt.find('{');
			const auto close = fmt.find('}');
			if (open == std::string::npos || close == std::string::npos || close < open) {
				return fmt;
			}
			const auto word = [](const std::string& part) {
				const auto a = part.find_first_not_of(' ');
				if (a == std::string::npos) {
					return part;
				}
				const auto b = part.find_last_not_of(' ');
				return part.substr(0, a) + Lang::T(part.substr(a, b - a + 1).c_str()) + part.substr(b + 1);
			};
			return word(fmt.substr(0, open)) + fmt.substr(open, close - open + 1) + word(fmt.substr(close + 1));
		}

		// "{1} seconds" -> "%.1f seconds" (a % in the text is escaped)
		std::string PrintfFormat(const std::string& fmt)
		{
			const auto esc = [](std::string s) {
				std::string o;
				for (char ch : s) {
					o += ch;
					if (ch == '%') {
						o += '%';
					}
				}
				return o;
			};
			const auto open = fmt.find('{');
			const auto close = fmt.find('}');
			if (open == std::string::npos || close == std::string::npos || close < open) {
				return "%.1f";
			}
			const int decimals = std::clamp(std::atoi(fmt.substr(open + 1, close - open - 1).c_str()), 0, 4);
			return esc(fmt.substr(0, open)) + "%." + std::to_string(decimals) + "f" + esc(fmt.substr(close + 1));
		}

		void RenderPage(std::size_t a_page)
		{
			g_viewed = g_ticks.load();
			if (a_page >= g_pages.size()) {
				return;
			}
			Lang::Ensure(Bridge::Cfg().language);
			if (Lang::Code() != g_textLang) {
				SKSE::GetTaskInterface()->AddTask([code = Lang::Code()] {  // the labels come from NFF's file of the new language: read it, then work the pages out again
					LoadTranslation(code);
					for (auto& p : g_pages) {
						RunPage(p);
					}
				});
			}
			TextWrapped("%s", Lang::T("Mirror of NFF's own menu page: the values are worked out from NFF itself. Plain on/off switches and sliders can be changed here once you allow it below; "
			                         "everything else (menus, buttons, options that trigger an action) still has to be changed in NFF's SkyUI menu."));
			g_allowEdit = Bridge::Cfg().mcmAllowEdit;  // the config is read after this page was registered, so take it here
			bool allow = g_allowEdit.load();
			if (Checkbox(Lang::T("Allow changes from this menu (on/off switches and sliders that need no extra action)"), &allow)) {
				g_allowEdit = allow;
				Bridge::Cfg().mcmAllowEdit = allow;
				Bridge::SaveConfig();
			}
			std::lock_guard lk(g_lock);
			if (BeginTable("##opts", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp, ImVec2(0.0f, std::max(200.0f, GetContentRegionAvail().y - 10.0f)))) {
				TableSetupScrollFreeze(0, 1);
				TableSetupColumn(Lang::T("Setting"), ImGuiTableColumnFlags_WidthStretch, 4.0f);
				TableSetupColumn(Lang::T("Value"), ImGuiTableColumnFlags_WidthStretch, 2.0f);
				TableHeadersRow();
				for (const auto& r : g_pages[a_page].rows) {
					TableNextRow();
					TableSetColumnIndex(0);
					const std::string label = Lang::T(r.label.c_str());  // NFF's own text is already in the chosen language; this mod's English texts and the odd literal of NFF's are looked up
					if (r.header) {
						TextColored(ImVec4(0.64f, 0.65f, 0.96f, 1.0f), "%s", label.c_str());
						continue;
					}
					if (r.disabled) {
						TextDisabled("%s", label.c_str());
					} else {
						TextUnformatted(label.c_str());
					}
					TableSetColumnIndex(1);
					const auto act = (g_allowEdit.load() && !r.disabled && r.hasNum && !r.id.empty()) ? g_actions.find(r.id) : g_actions.end();
					if (act != g_actions.end() && act->second["type"] == r.kind) {
						const std::string wid = "##" + r.id;
						if (r.kind == "toggle") {
							bool on = r.num != 0;
							if (Checkbox(wid.c_str(), &on)) {
								Apply(r.id, on ? 1 : 0);
							}
						} else {
							const double lo = act->second["min"].get<double>(), hi = act->second["max"].get<double>(), step = act->second["step"].get<double>();
							float        v = g_editId == r.id ? g_editVal : static_cast<float>(r.num);
							SetNextItemWidth(-1.0f);
							if (SliderFloat(wid.c_str(), &v, static_cast<float>(lo), static_cast<float>(hi), PrintfFormat(TranslateUnits(r.fmt)).c_str())) {
								g_editId = r.id;
								g_editVal = v;
							}
							if (IsItemDeactivatedAfterEdit()) {
								double snapped = step > 0 ? lo + std::round((g_editVal - lo) / step) * step : g_editVal;
								Apply(r.id, std::clamp(snapped, lo, hi));
								g_editId.clear();
							}
						}
					} else {
						std::string shown = r.value;
						if (r.chrome) {
							shown = shown.rfind("key ", 0) == 0 ? std::string(Lang::T("key ")) + shown.substr(4) : std::string(Lang::T(shown.c_str()));
						} else if (r.kind == "slider" && r.hasNum && !r.fmt.empty()) {
							shown = Format(TranslateUnits(r.fmt), r.num);
						}
						if (r.disabled) {
							TextDisabled("%s", shown.c_str());
						} else {
							TextUnformatted(shown.c_str());
						}
					}
				}
				EndTable();
			}
		}

		void __stdcall Page0() { RenderPage(0); }
		void __stdcall Page1() { RenderPage(1); }
		void __stdcall Page2() { RenderPage(2); }
		void __stdcall Page3() { RenderPage(3); }
	}

	bool Available() { return g_loaded; }

	void Load()
	{
		std::ifstream in("Data/SKSE/Plugins/NFFBridge/mcm_table.json");
		if (!in) {
			SKSE::log::info("no mcm_table.json: NFF's pages are not mirrored");
			return;
		}
		const auto j = json::parse(in, nullptr, false, true);
		if (j.is_discarded() || !j.contains("programs")) {
			SKSE::log::error("mcm_table.json is not valid (it needs the programs section: regenerate it)");
			return;
		}
		static const std::pair<const char*, const char*> kOrder[] = { { "Activity", "Activity" }, { "Gameplay", "Gameplay" }, { "Quest", "Interaction" }, { "System", "System" } };
		for (const auto& [key, title] : kOrder) {
			Page p;
			p.name = title;
			if (j["programs"].contains(key)) {
				p.program = j["programs"][key];
			}
			g_pages.push_back(std::move(p));
		}
		if (j.contains("arrays")) {
			for (const auto& [name, arr] : j["arrays"].items()) {
				g_arrays[name] = arr.get<std::vector<std::string>>();
			}
		}
		if (j.contains("actions")) {
			for (const auto& [id, a] : j["actions"].items()) {
				g_actions[id] = a;
			}
		}
		Lang::Ensure(Bridge::Cfg().language);
		LoadTranslation(Lang::Code());
		g_loaded = true;
		SKSE::log::info("NFF pages mirrored: {} pages, {} string arrays", g_pages.size(), g_arrays.size());
	}

	void Refresh()
	{
		++g_ticks;
		if (!g_loaded || g_ticks.load() - g_viewed.load() > 3) {
			return;  // nobody is looking
		}
		for (auto& p : g_pages) {
			RunPage(p);
		}
	}

	void RegisterPages()
	{
		if (!g_loaded) {
			return;
		}
		SKSEMenuFramework::AddSectionItem("NFF: Activity", Page0);
		SKSEMenuFramework::AddSectionItem("NFF: Gameplay", Page1);
		SKSEMenuFramework::AddSectionItem("NFF: Interaction", Page2);
		SKSEMenuFramework::AddSectionItem("NFF: System", Page3);
	}
}
