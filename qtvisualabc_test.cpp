// Tests all classes and dialogs of the desktop version, used to measure the code coverage
//
// The external programs (abc2midi, abcm2ps, convert and timidity) are
// put in a temporary folder that is used as the PATH, so that
// both the presence and absence of these programs can be tested.
// timidity is replaced by a program that does nothing,
// so that the tests do not need a sound device.
#include <cstdlib>
#include <deque>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>

#include "qtvisualabcchordsdialog.h"
#include "qtvisualabcmaindialog.h"
#include "qtvisualabcmenudialog.h"
#include "visualabccheckprerequisites.h"
#include "visualabcchords.h"
#include "visualabcmaindialog.h"
#include "visualabcmenudialog.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

/// The folder that is used as the PATH
std::string path_folder;

/// The PATH before the tests, to find the real programs
std::string original_path;

/// Use a PATH with only the programs given.
/// Ghostscript (gs) is always present, as convert needs it
void set_programs(std::vector<std::string> programs)
{
  programs.push_back("gs");
  QDir dir(path_folder.c_str());
  for (const QString& f: dir.entryList(QDir::Files | QDir::System)) { dir.remove(f); }
  for (const std::string& program: programs)
  {
    const std::string target{path_folder + "/" + program};
    if (program == "timidity")
    {
      std::ofstream f(target);
      f << "#!/bin/sh\nexit 0\n";
      f.close();
      QFile::setPermissions(target.c_str(), QFile::ReadOwner | QFile::ExeOwner);
    }
    else
    {
      const QString real = QStandardPaths::findExecutable(program.c_str(), QString(original_path.c_str()).split(':'));
      check(!real.isEmpty(), "Program " + program + " must be installed for the tests");
      QFile::link(real, target.c_str());
    }
  }
  setenv("PATH", path_folder.c_str(), 1);
}

void use_all_programs()
{
  set_programs( { "abc2midi", "abcm2ps", "convert", "timidity" } );
}

std::string get_long_tune()
{
  std::string s{"X:1\nT:Long\nL:1/4\nK:C\n"};
  for (int i=0; i!=200; ++i) { s += "CDEF | GABc | cBAG | FEDC |\n"; }
  return s;
}

void test_check_prerequisites()
{
  const std::vector<std::string> programs { "abc2midi", "abcm2ps", "convert", "timidity" };
  for (int n=0; n!=4; ++n)
  {
    set_programs(std::vector<std::string>(programs.begin(), programs.begin() + n));
    try
    {
      ribi::CheckPrerequisites();
      check(false, "Absence of " + programs[n] + " must be detected");
    }
    catch (const std::runtime_error& e)
    {
      check(std::string(e.what()).find(programs[n]) != std::string::npos, "Absence of " + programs[n] + " is reported");
    }
  }
  use_all_programs();
  try
  {
    ribi::CheckPrerequisites();
  }
  catch (const std::runtime_error&)
  {
    check(false, "All prerequisites are present");
  }
}

void test_chords()
{
  check(ribi::GetChords().size() == 6, "GetChords");
}

void test_main_dialog()
{
  const ribi::VisualAbcMainDialog d;
  std::string text;
  for (const std::string& line: d.GetAbcFriday()) { text += line + '\n'; }
  check(text.find("T:Friday") != std::string::npos, "Friday has a title");

  use_all_programs();
  d.ConvertToPng(text);
  check(QFile::exists(d.m_png_filename.c_str()), "Convert to one image");
  d.ConvertToPng(get_long_tune());
  check(!QFile::exists(d.m_png_filename.c_str()), "A long tune does not result in one image");
  check(QFile::exists(d.m_pngs_filename.c_str()), "A long tune results in multiple images");
  d.ConvertToMid(text);
  check(QFile::exists(d.m_mid_filename.c_str()), "Convert to MIDI");
  d.PlayMid();

  set_programs( { "abcm2ps" } );
  try { d.ConvertToPng(text); check(false, "Absence of convert must be detected"); }
  catch (const std::runtime_error&) {}

  set_programs( {} );
  try { d.ConvertToPng(text); check(false, "Absence of abcm2ps must be detected"); }
  catch (const std::runtime_error&) {}
  try { d.ConvertToMid(text); check(false, "Absence of abc2midi must be detected"); }
  catch (const std::runtime_error&) {}
  try { d.PlayMid(); check(false, "Absence of timidity must be detected"); }
  catch (const std::runtime_error&) {}
  use_all_programs();
}

void test_menu_dialog()
{
  ribi::VisualAbcMenuDialog d;
  check(d.Execute( { "VisualAbc" } ) == 0, "Run without arguments");
  check(d.Execute( { "VisualAbc", "nonsense" } ) == 0, "Run with an unknown argument");
  check(!d.GetAbout().GetFileTitle().empty(), "About");
  check(!d.GetVersion().empty(), "Version");
}

/// The filenames to select in the next file dialogs.
/// An empty filename cancels the dialog
std::deque<std::string> filenames_to_select;

void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer;
  QObject::connect(timer, &QTimer::timeout,
    []()
    {
      QWidget * const w = QApplication::activeModalWidget();
      if (!w) return;
      QFileDialog * const file_dialog = dynamic_cast<QFileDialog*>(w);
      if (file_dialog && !filenames_to_select.empty() && !filenames_to_select.front().empty())
      {
        file_dialog->findChild<QLineEdit*>("fileNameEdit")->setText(
          QDir::current().absoluteFilePath(filenames_to_select.front().c_str())
        );
        filenames_to_select.pop_front();
        static_cast<QDialog*>(file_dialog)->accept();
        return;
      }
      if (file_dialog && !filenames_to_select.empty()) filenames_to_select.pop_front();
      w->close();
    }
  );
  timer->start(100);
}

void test_qt_chords_dialog()
{
  ribi::QtVisualAbcChordsDialog d;
  d.show();
  check(d.isVisible(), "Chords dialog can be shown");
}

void test_qt_main_dialog()
{
  use_all_programs();
  ribi::QtVisualAbcMainDialog d;
  d.show();
  d.resize(800, 600);
  QApplication::processEvents();
  check(d.windowTitle() == "Visual ABC", "Main dialog converts the start tune");
  QPushButton * const button_convert = d.findChild<QPushButton*>("button_convert");
  QPushButton * const button_play = d.findChild<QPushButton*>("button_play");
  QPlainTextEdit * const edit_text = d.findChild<QPlainTextEdit*>("edit_text");
  const QString text = edit_text->toPlainText();

  edit_text->setPlainText(get_long_tune().c_str());
  button_convert->click();
  check(d.windowTitle() == "Visual ABC", "Main dialog converts a long tune");
  edit_text->setPlainText(text);

  button_play->click();
  check(d.windowTitle() == "Visual ABC", "Main dialog plays a tune");

  set_programs( {} );
  button_convert->click();
  check(d.windowTitle().contains("cannot convert"), "Main dialog shows a conversion error");
  button_play->click();
  check(d.windowTitle().contains("cannot play"), "Main dialog shows a play error");
  use_all_programs();

  QPushButton * const button_save = d.findChild<QPushButton*>("label_save");
  filenames_to_select = { "" };
  button_save->click();
  filenames_to_select = { "saved.abc" };
  button_save->click();
  check(filenames_to_select.empty(), "All file dialogs are shown");
  check(QFile::exists("saved.abc"), "Main dialog saves the ABC text");
}

void test_qt_menu_dialog()
{
  ribi::QtVisualAbcMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  // Work in a temporary folder, as the program creates files
  QTemporaryDir work_folder;
  QTemporaryDir programs_folder;
  original_path = std::getenv("PATH");
  const QString original_folder{QDir::currentPath()};
  QDir::setCurrent(work_folder.path());
  path_folder = programs_folder.path().toStdString();

  test_check_prerequisites();
  test_chords();
  test_main_dialog();
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_chords_dialog();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  setenv("PATH", original_path.c_str(), 1);
  QDir::setCurrent(original_folder);

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
