# Shared by the Switch build and the desktop widget audit.
from pathlib import Path
widget = "FrontEndLib/FileDialogWidget.cpp"
change(widget, "if (!wFilename.empty())\n\t\tthis->pFilenameTextBox->SetText(wFilename.c_str());",
       "if (!this->bWriting || !wFilename.empty())\n\t\tthis->pFilenameTextBox->SetText(wFilename.c_str());")
# PopulateFileList runs for both filter changes and directory changes.
change(widget, "this->pFileListBoxWidget->AddItem(++wCount, wstr->c_str());\n\t}",
       """this->pFileListBoxWidget->AddItem(++wCount, wstr->c_str());
    }
    if (!this->bWriting) {
        if (wCount) this->pFileListBoxWidget->SelectLine(0);
        SelectFile();
    }""")
with open(widget,"ab") as out:
    out.write(b"\n"+Path(__file__).with_name("file_dialog.inc").read_bytes()+b"\n")
screen=Path("FrontEndLib/Screen.cpp")
data=screen.read_bytes()
pos=data.index(b"UINT CScreen::SelectFiles(")
old=b"dwTagNo = this->pFileBox->Display();"
assert old in data[pos:]
screen.write_bytes(data[:pos]+data[pos:].replace(old,b"""extern void nxFocusImport(CFileDialogWidget&);
        nxFocusImport(*this->pFileBox);
        dwTagNo = this->pFileBox->Display(false);""",1))
