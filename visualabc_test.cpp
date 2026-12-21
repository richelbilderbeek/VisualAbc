// Tests of the music classes of VisualAbc.
// Each test is a function that starts with 'test', and uses assert to test.
// Built by VisualAbcTest.pro
#include <cassert>
#include <iostream>

#include <stdexcept>
#include <string>

#include "musicchord.h"
#include "musicnote.h"
#include "musicscale.h"

using ribi::Music::Note;

void test_note_from_int_to_int()
{
  assert(Note(0).ToInt() == 0);
  assert(Note(1).ToInt() == 1);
}

void test_note_to_str()
{
  assert(Note(0).ToStr() == "C");
  assert(Note(2).ToStr() == "D");
}

void test_all_notes()
{
  assert(!Note::GetAllNotes().empty());
}

void test_major_chord()
{
  const ribi::Music::ChordMajor chord(Note(0));
  assert(chord.GetName() == "major");
  assert(chord.GetNotes().size() == 3);
}

void test_note_from_int()
{
  for (int i=0; i!=24; ++i)
  {
    assert(Note(i).ToInt() == i % 12);
  }
  try
  {
    Note(-1);
    assert(!"A negative note must throw");
  }
  catch (const std::logic_error&) {}
}

void test_note_from_str()
{
  for (const std::string s: { "C", "C#", "Db", "D", "E", "Eb", "F", "F#", "G", "Gb", "A", "A#", "B", "Bb" })
  {
    assert(Note(s).ToStr() == s);
  }
  assert(Note("Cb").ToInt() == 11);
  for (const std::string s: { "", "H", "c", "C#b", "Cx" })
  {
    try
    {
      Note n(s);
      assert(!"An invalid note must throw");
    }
    catch (const std::logic_error&) {}
  }
}

void test_note_from_letter()
{
  assert(Note(Note::Letter::E, Note::Accidental::flat).ToStr() == "Eb");
  assert(Note().ToStr() == "C");
}

void test_note_operators()
{
  assert(Note("C#") == Note("Db"));
  assert(Note("C") < Note("D"));
  assert(!Note::GetVersion().empty());
  assert(!Note::GetVersionHistory().empty());
}

void test_chords()
{
  using ribi::Music::Chord;
  const auto chords = Chord::CreateAllChords();
  assert(chords.size() == 12 * 8);
  for (const auto& chord: chords)
  {
    assert(!chord->GetName().empty());
    assert(chord->GetNotes().size() >= 3);
    assert(Chord::CreateChord(chord->ToStr())->ToStr() == chord->ToStr());
  }
  assert(Chord::CountSameNotes(Chord::CreateChord("C"), Chord::CreateChord("Am")) == 2);
  assert(!Chord::GetVersion().empty());
  assert(!Chord::GetVersionHistory().empty());
  Chord::Test();
}

void test_scales()
{
  using ribi::Music::Scale;
  const auto scales = Scale::CreateScales(Note("C"));
  assert(scales.size() == 9);
  for (const auto& scale: scales)
  {
    assert(Scale::CreateScale(scale->GetName(), Note("C"))->GetName() == scale->GetName());
    assert(scale->GetNotes().front() == Note("C"));
  }
  const auto major = Scale::CreateScale("major", Note("C"));
  assert(major->Fits(ribi::Music::Chord::CreateChord("C")));
  assert(!major->Fits(ribi::Music::Chord::CreateChord("C#")));
  try
  {
    Scale::CreateScale("nonsense", Note("C"));
    assert(!"An unknown scale name must throw");
  }
  catch (const std::logic_error&) {}
  assert(!Scale::GetVersion().empty());
  assert(!Scale::GetVersionHistory().empty());
  Scale::Test();
}

int main()
{
  test_note_from_int_to_int();
  test_note_to_str();
  test_all_notes();
  test_major_chord();
  test_note_from_int();
  test_note_from_str();
  test_note_from_letter();
  test_note_operators();
  test_chords();
  test_scales();
  std::cout << "All tests passed\n";
}
