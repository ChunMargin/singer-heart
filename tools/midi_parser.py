"""
MIDI Parser for ESP32 Dual-Buzzer Music Project
=================================================
Converts two separate MIDI files (Bass and Soprano) into C++ arrays
formatted as: {absolute_timestamp_ms, frequency_hz}

Usage:
    python midi_parser.py --bass bass.mid --soprano soprano.mid [--output output.h]

Dependencies:
    pip install mido
"""

import argparse
import math
import sys
from pathlib import Path

try:
    import mido
except ImportError:
    print("ERROR: Library 'mido' not found.")
    print("Install it with: pip install mido")
    sys.exit(1)


# ---------------------------------------------------------------------------
# MIDI Note → Frequency Conversion
# ---------------------------------------------------------------------------
def midi_note_to_freq(note: int) -> int:
    """
    Convert a MIDI note number (0-127) to frequency in Hz.
    Uses the standard formula: f = 440 * 2^((note - 69) / 12)
    Returns an integer (rounded) since ESP32 ledc works with int frequencies.
    """
    freq = 440.0 * math.pow(2.0, (note - 69) / 12.0)
    return round(freq)


# ---------------------------------------------------------------------------
# Core Extraction: MIDI File → List of (timestamp_ms, frequency)
# ---------------------------------------------------------------------------
def extract_events_from_file(midi_path: str):
    """
    Extract note events from a MIDI file and return a list of tuples:
        [(absolute_time_ms, frequency_hz), ...]
    """
    try:
        midi_file = mido.MidiFile(midi_path)
    except Exception as e:
        print(f"ERROR: Could not read MIDI file '{midi_path}': {e}")
        sys.exit(1)

    ticks_per_beat = midi_file.ticks_per_beat

    # --- Build a global tempo map from all tracks ---
    tempo_map = []  # [(absolute_tick, microseconds_per_beat)]
    for track in midi_file.tracks:
        abs_tick = 0
        for msg in track:
            abs_tick += msg.time
            if msg.type == "set_tempo":
                tempo_map.append((abs_tick, msg.tempo))

    # Sort and deduplicate by tick
    tempo_map.sort(key=lambda x: x[0])
    if not tempo_map:
        # Default MIDI tempo: 120 BPM = 500000 µs/beat
        tempo_map = [(0, 500000)]

    # --- Convert ticks to milliseconds using the tempo map ---
    def ticks_to_ms(target_tick: int) -> int:
        """Convert absolute ticks to absolute milliseconds using the tempo map."""
        ms = 0.0
        prev_tick = 0
        current_tempo = tempo_map[0][1]  # µs per beat

        for map_tick, map_tempo in tempo_map:
            if map_tick >= target_tick:
                break
            # Accumulate time from prev_tick to this tempo change point
            delta_ticks = map_tick - prev_tick
            ms += (delta_ticks / ticks_per_beat) * (current_tempo / 1000.0)
            prev_tick = map_tick
            current_tempo = map_tempo

        # Remaining ticks after last tempo change
        remaining = target_tick - prev_tick
        ms += (remaining / ticks_per_beat) * (current_tempo / 1000.0)
        return round(ms)

    # --- Walk through all tracks and collect note events ---
    events = []
    
    for track in midi_file.tracks:
        abs_tick = 0
        for msg in track:
            abs_tick += msg.time

            if msg.type == "note_on" and msg.velocity > 0:
                time_ms = ticks_to_ms(abs_tick)
                freq = midi_note_to_freq(msg.note)
                events.append((time_ms, freq))

            elif msg.type == "note_off" or (msg.type == "note_on" and msg.velocity == 0):
                time_ms = ticks_to_ms(abs_tick)
                events.append((time_ms, 0))

    # Sort by time across all tracks
    events.sort(key=lambda x: x[0])

    return events


# ---------------------------------------------------------------------------
# Post-processing: Remove redundant events & clean up
# ---------------------------------------------------------------------------
def clean_events(events):
    """
    Clean up the event list:
    1. Merge consecutive silence (0 Hz) events at the same timestamp.
    2. If multiple note_on events happen at the exact same ms, keep only the last
       (monophonic — one buzzer can only play one note at a time).
    3. Ensure the track ends with a silence marker.
    """
    if not events:
        return events

    cleaned = []
    i = 0
    while i < len(events):
        time_ms, freq = events[i]

        # Look ahead for events at the same timestamp
        j = i + 1
        while j < len(events) and events[j][0] == time_ms:
            j += 1

        # Among events at the same timestamp, pick the last note_on if any,
        # otherwise pick the silence.
        group = events[i:j]
        notes_on = [e for e in group if e[1] > 0]
        if notes_on:
            cleaned.append(notes_on[-1])  # last note_on wins (monophonic)
        else:
            cleaned.append(group[-1])  # silence

        i = j

    # Ensure the track ends with silence
    if cleaned and cleaned[-1][1] != 0:
        cleaned.append((cleaned[-1][0] + 50, 0))

    return cleaned


# ---------------------------------------------------------------------------
# Output: Generate C++ Header Content
# ---------------------------------------------------------------------------
def generate_cpp_header(bass_events, soprano_events, song_name="song"):
    """
    Generate a C++ header file string containing two arrays:
        const uint32_t BASS_TRACK[][2] = { {ms, freq}, ... };
        const uint32_t SOPRANO_TRACK[][2] = { {ms, freq}, ... };
    """
    lines = []
    lines.append("// ==============================================")
    lines.append(f"// Auto-generated by midi_parser.py")
    lines.append(f"// Song: {song_name}")
    lines.append("// Format: {{timestamp_ms, frequency_hz}}")
    lines.append("//   frequency_hz = 0 means silence (note off)")
    lines.append("// ==============================================")
    lines.append("#pragma once")
    lines.append("")
    lines.append("#include <Arduino.h>")
    lines.append("")

    # --- Bass Track ---
    lines.append(f"// Bass Track: {len(bass_events)} events")
    lines.append(f"const uint32_t BASS_TRACK[][2] PROGMEM = {{")
    for i, (t, f) in enumerate(bass_events):
        comma = "," if i < len(bass_events) - 1 else ""
        lines.append(f"    {{{t}, {f}}}{comma}")
    lines.append("};")
    lines.append(f"const int BASS_TRACK_LEN = {len(bass_events)};")
    lines.append("")

    # --- Soprano Track ---
    lines.append(f"// Soprano Track: {len(soprano_events)} events")
    lines.append(f"const uint32_t SOPRANO_TRACK[][2] PROGMEM = {{")
    for i, (t, f) in enumerate(soprano_events):
        comma = "," if i < len(soprano_events) - 1 else ""
        lines.append(f"    {{{t}, {f}}}{comma}")
    lines.append("};")
    lines.append(f"const int SOPRANO_TRACK_LEN = {len(soprano_events)};")
    lines.append("")

    # --- Song duration ---
    max_time = 0
    if bass_events:
        max_time = max(max_time, bass_events[-1][0])
    if soprano_events:
        max_time = max(max_time, soprano_events[-1][0])
    lines.append(f"const unsigned long SONG_DURATION_MS = {max_time};")
    lines.append("")

    return "\n".join(lines)


# ---------------------------------------------------------------------------
# Main Entry Point
# ---------------------------------------------------------------------------
def main():
    parser = argparse.ArgumentParser(
        description="Convert separate Bass and Soprano MIDI files to C++ arrays for ESP32 buzzer playback.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # Convert bass.mid and soprano.mid:
  python midi_parser.py --bass bass.mid --soprano soprano.mid --output song_data.h
        """
    )
    parser.add_argument("--bass", required=True, help="Path to the Bass MIDI file (.mid)")
    parser.add_argument("--soprano", required=True, help="Path to the Soprano MIDI file (.mid)")
    parser.add_argument("--output", "-o", default="song_data.h",
                        help="Output header file name (default: song_data.h)")

    args = parser.parse_args()

    # --- Verify files exist ---
    bass_path = Path(args.bass)
    soprano_path = Path(args.soprano)
    
    if not bass_path.exists():
        print(f"ERROR: Bass MIDI file not found: {bass_path}")
        sys.exit(1)
        
    if not soprano_path.exists():
        print(f"ERROR: Soprano MIDI file not found: {soprano_path}")
        sys.exit(1)

    print(f"  Processing Bass MIDI    : {bass_path.name}")
    print(f"  Processing Soprano MIDI : {soprano_path.name}")

    # --- Extract events ---
    bass_raw = extract_events_from_file(str(bass_path))
    soprano_raw = extract_events_from_file(str(soprano_path))

    print(f"\n  Raw events — Bass: {len(bass_raw)}, Soprano: {len(soprano_raw)}")

    # --- Clean events ---
    bass_clean = clean_events(bass_raw)
    soprano_clean = clean_events(soprano_raw)

    print(f"  Cleaned    — Bass: {len(bass_clean)}, Soprano: {len(soprano_clean)}")

    # --- Calculate memory estimate ---
    total_events = len(bass_clean) + len(soprano_clean)
    memory_bytes = total_events * 8  # 2x uint32_t = 8 bytes per event
    print(f"\n  Total events : {total_events}")
    print(f"  Memory est.  : {memory_bytes} bytes ({memory_bytes / 1024:.1f} KB)")

    # --- Duration ---
    max_time = 0
    if bass_clean:
        max_time = max(max_time, bass_clean[-1][0])
    if soprano_clean:
        max_time = max(max_time, soprano_clean[-1][0])
    print(f"  Song duration: {max_time} ms ({max_time / 1000:.1f} s)")

    # --- Generate output ---
    # We'll just use a generic song name or based on output file
    song_name = Path(args.output).stem
    header_content = generate_cpp_header(bass_clean, soprano_clean, song_name)

    output_file = Path(args.output)
    output_file.write_text(header_content, encoding="utf-8")

    print(f"\n  ✓ Output saved to: {output_file.resolve()}")
    print(f"  Copy this .h file into your Arduino/ESP32 project's src/ folder.\n")


if __name__ == "__main__":
    main()
