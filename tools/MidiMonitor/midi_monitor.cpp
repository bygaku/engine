/**
 * @copyright 2026 RONDO Engine
 * @brief MIDI入力モニタ
 */

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#include "RtMidi.h"

namespace {
using clock = std::chrono::steady_clock;

// 開始時刻を保持。
struct MonitorState {
	clock::time_point start_time;
};

/**
 * @brief MIDIステータスバイトに対応するメッセージ種別名を取得する。
 * @param status MIDIメッセージのステータスバイト
 * @return メッセージ種別名を表す文字列
 *
 * @note 対応: MIDI 1.0
 */
const char* MessageTypeName(uint8_t status) {
	switch (status & 0xF0) {
		case 0x80: return "Note Off";
		case 0x90: return "Note On";
		case 0xA0: return "Poly Pressure";
		case 0xB0: return "Control Change";
		case 0xC0: return "Program Change";
		case 0xD0: return "Channel Pressure";
		case 0xE0: return "Pitch Bend";
		default:   return "System";
	}
}

/**
 * @brief
 * MIDIメッセージの受信時刻、経過時間、生バイト列、種別、チャンネル、値を表示する。
 * @param elapsed_sec 監視開始からの経過秒数
 * @param delta_sec 直前のMIDIメッセージからの経過秒数
 * @param bytes 受信したMIDIメッセージ
 */
void PrintMessage(double elapsed_sec, double delta_sec, const std::vector<unsigned char>& bytes) {
	if (bytes.empty()) return;

	// タイムスタンプを表示。
	std::printf("%7.4f s (+%7.4f)  ", elapsed_sec, delta_sec);

	// バイト列 を解析。
	for (size_t i = 0; i < 3; ++i) {
		if (i < bytes.size()) {
			std::printf("%02X ", bytes[i]);
		} else {
			std::printf("   ");
		}
	}

	// 1バイト の上位 4bit にメッセージ種別。
	const uint8_t status = bytes[0];
	std::printf(" %-16s", MessageTypeName(status));

	if (status < 0xF0) {
		// 下位 4bit + 1 がチャンネル。
		const int channel = (status & 0x0F) + 1;
		std::printf(" ch = %2d", channel);

		if ((status & 0xF0) == 0xE0 && bytes.size() >= 3) {
			// Pitch Bend は 2バイトで 14bit の値(中央 8192)。
			const int value = bytes[1] | (bytes[2] << 7);
			std::printf("  value = %5d", value);
		} else {
			if (bytes.size() >= 2) std::printf("  num = %3d", bytes[1]);
			if (bytes.size() >= 3) std::printf("  value = %3d", bytes[2]);
		}
	} else {
		std::printf(" (%zu bytes)", bytes.size());
	}

	std::printf("\n");
	(void)std::fflush(stdout);
}

/**
 * @brief RtMidiから受信したMIDIメッセージを処理して表示する。
 * @param delta_sec 直前のMIDIメッセージからの経過秒数
 * @param bytes 受信したMIDIメッセージのバイト列
 * @param user_data 監視開始時刻を保持するMonitorStateへのポインタ
 *
 * @note RtMidiの受信コールバックとして登録し、呼び出される。
 */
void OnMidiMessage(double delta_sec, std::vector<unsigned char>* bytes, void* user_data) {
	const auto*  state       = static_cast<const MonitorState*>(user_data);
	const double elapsed_sec = std::chrono::duration<double>(clock::now() - state->start_time).count();
	PrintMessage(elapsed_sec, delta_sec, *bytes);
}

/**
 * @brief 指定された条件に一致するMIDI入力ポート番号を検索する。
 * @param midi_in 検索対象のMIDI入力インスタンス
 * @param query ポート番号またはポート名の一部を表す検索文字列
 * @return 一致するポート番号。見つからない場合は -1 。
 *
 * @note query が数字のみの場合はポート番号として扱い、範囲外の場合は -1
 * を返す。
 * @note query が文字列である場合は、ポート名に query を含む最初のポートを返す。
 */
int FindPort(RtMidiIn* midi_in, const std::string& query) {
	if (query.empty()) return -1;

	const unsigned int port_count = midi_in->getPortCount();

	// 数字だけならポート番号として扱う。
	if (query.find_first_not_of("0123456789") == std::string::npos) {
		const int index = std::stoi(query);
		return index < static_cast<int>(port_count) ? index : -1;
	}

	for (unsigned int i = 0; i < port_count; ++i) {
		if (midi_in->getPortName(i).find(query) != std::string::npos) return static_cast<int>(i);
	}

	return -1;
}

}  // namespace

int main(int argc, char** argv) {
	try {
		RtMidiIn midi_in;

		// 接続されている MIDI 機器の数。
		const unsigned int port_count = midi_in.getPortCount();
		std::cout << "現在接続中の MIDI 入力ポート: " << port_count << " 個\n";
		std::cout << "一覧: \n";

		// 接続されている MIDI 機器を順番に表示。
		for (unsigned int i = 0; i < port_count; ++i) {
			std::cout << "  [" << i << "] " << midi_in.getPortName(i) << "\n";
		}

#pragma region Hint
		if (argc < 2) {
			std::cout << "\n開くポートを指定してください。\n"
			          << "  midi_monitor <番号>	例: midi_monitor 0\n"
			          << "  midi_monitor <文字列>	例: midi_monitor DDJ\n";
			return 1;
		}
		if (argc > 2) {
			std::cout << "\n引数が多すぎます。空白を含む場合は\"\"で囲ってください。\n"
			          << "  midi_monitor <文字列 空白含>	例: midi_monitor \"DDJ 400\" \n";
			return 1;
		}
#pragma endregion

		const std::string query = argv[1];
		const int         port  = FindPort(&midi_in, query);

		// 一致する MIDI 機器が見つからない。
		if (port < 0) {
			std::cout << "\"" << query << "\" に一致するポートがありません。\n";
			return 1;
		}

		// モニタ開始時刻を UserData
		// としてコールバック内で受け取れるように渡す。
		MonitorState state{clock::now()};
		midi_in.setCallback(&OnMidiMessage, &state);

		// SysEx・タイミングクロック・アクティブセンシングは表示しない。
		midi_in.ignoreTypes(true, true, true);
		midi_in.openPort(static_cast<unsigned int>(port));

		std::cout << "\n[" << port << "] " << midi_in.getPortName(static_cast<unsigned int>(port))
		          << " を受信中。Enter で終了します。\n\n";

		// 'Enter' でアプリケーションを終了させる。
		std::string line;
		std::getline(std::cin, line);

		// ポートを閉じる。
		midi_in.closePort();
	} catch (const RtMidiError& error) {
		// errorの内容を表示。
		error.printMessage();
		return 1;
	}

	return 0;
}
