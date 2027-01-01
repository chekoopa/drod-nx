"""Offline Windows SD archive builder. Never write into a source installation."""
import argparse
import hashlib
import os
from pathlib import Path
import queue
import shutil
import subprocess
import sys
import tarfile
import tempfile
import threading
import zipfile

if not getattr(sys, 'frozen', False):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'desktop'))
import audio
import hold_styles
from package import package
from stage_help import stage_help

RES = Path(sys._MEIPASS) if getattr(sys, 'frozen', False) else Path(__file__).parent / 'out'
CLASSIC = '6b5e746e0e948a6a2b2b7ff9df3226db448fef0ce04e29f28f4829b4fd5a8188'
CLASSIC_URL = ('https://raw.githubusercontent.com/CaravelGames/drod/'
               '3cd4e847d7efeaf88c303b319d413fb8a68f3954/Data/drod5_0.dat')
TSS = 'f44aab925d2b5336af36479ea0d1cd80c9efb2e67192360ef081f97c6ae5a950'


def windows_russian():
    if sys.platform != 'win32':
        return False
    import ctypes
    return (ctypes.windll.kernel32.GetUserDefaultUILanguage() & 0x3ff) == 0x19


RUSSIAN = windows_russian()


def tr(ru, en):
    return ru if RUSSIAN else en


def classic_base(path):
    if path.is_dir():
        for rel in ('switch/drod/Data/drod5_0.dat', 'Data/drod5_0.dat', 'drod5_0.dat'):
            if (path/rel).is_file():
                path = path/rel
                break
        else:
            raise ValueError(tr('В папке нет базы Classic drod5_0.dat.', 'No Classic drod5_0.dat in this folder.'))
    if path.suffix.lower() == '.dat':
        with path.open('rb') as f:
            data = f.read(431724)
    elif zipfile.is_zipfile(path):
        with zipfile.ZipFile(path) as z:
            for entry in z.infolist():
                if entry.file_size == 431723 and ('/'+entry.filename).endswith('/Data/drod5_0.dat'):
                    with z.open(entry) as f:
                        data = f.read(431724)
                    if hashlib.sha256(data).hexdigest() == CLASSIC:
                        return data
            raise ValueError(tr('В ZIP нет проверенной минимальной базы Classic.', 'The ZIP does not contain a supported Classic database.'))
    else:
        with tarfile.open(path, 'r:gz') as t:
            for entry in t:
                if entry.isfile() and entry.size == 431723 and ('/'+entry.name).endswith('/Data/drod5_0.dat'):
                    data = t.extractfile(entry).read(431724)
                    break
            else:
                raise ValueError(tr('В архиве Caravel нет Data/drod5_0.dat.', 'The Caravel archive has no Data/drod5_0.dat.'))
    if hashlib.sha256(data).hexdigest() != CLASSIC:
        raise ValueError(tr('Classic требует минимальную базу Caravel (431 723 байта).', 'Classic requires the small Caravel database (431,723 bytes).'))
    return data


def build(kdd, classic, tss, output, progress=print):
    if not kdd or not output or not (classic or tss):
        raise ValueError(tr('Укажите KDD, источник для Classic или Expanded и новый ZIP.', 'Choose KDD, Classic or Expanded, and a new ZIP file.'))
    target = Path(output).absolute()
    if target.suffix.lower() != '.zip' or target.exists():
        raise ValueError(tr('Выберите новое имя ZIP. Существующие файлы не заменяются.', 'Choose a new ZIP filename. Existing files are never replaced.'))
    legacy = Path(kdd)
    if (legacy/'Data/drod2_0.dat').is_file():
        legacy /= 'Data'
    for name in ('drod2_0.dat','data.dat','text.dat','Bitmaps/Cursor.png'):
        if not (legacy/name).is_file():
            raise ValueError(tr(f'KDD 2.0.x — отсутствует файл: {name}', f'KDD 2.0.x - missing file: {name}'))
    font = next((legacy/'Fonts'/n for n in ('times.ttf','tomnr.ttf')
                 if (legacy/'Fonts'/n).is_file() and (legacy/'Fonts'/n).stat().st_size), None)
    if font is None:
        raise ValueError(tr('KDD — отсутствует шрифт: Fonts/times.ttf или tomnr.ttf', 'Missing KDD font: Fonts/times.ttf or tomnr.ttf'))
    progress(tr('Проверка игровых баз…', 'Checking game databases...'))
    base = classic_base(Path(classic)) if classic else None
    if tss:
        modern = Path(tss)
        if modern.is_dir():
            modern = modern/'Data/drod5_0.dat' if (modern/'Data').is_dir() else modern/'drod5_0.dat'
        with modern.open('rb') as f:
            if hashlib.file_digest(f, 'sha256').hexdigest() != TSS:
                raise ValueError(tr('Неизвестная версия базы TSS. Нужен поддерживаемый drod5_0.dat (424 134 620 байт).', 'Unsupported TSS database. Select the tested drod5_0.dat (424,134,620 bytes).'))
    apps = []
    with tempfile.TemporaryDirectory(prefix='drod-', dir=target.parent) as tmp:
        root = Path(tmp)/'sd'
        for app, enabled in [('drod',classic),('drod-expanded',tss)]:
            if not enabled:
                continue
            apps.append(app)
            expanded = app == 'drod-expanded'
            mode = 'expanded' if expanded else 'classic'
            progress(tr('Подготовка ', 'Preparing ') + mode.title() + '…')
            folder = root/'switch'/app
            data, seed = folder/'Data', folder/'Initial'
            bits = data/'Bitmaps'
            bits.mkdir(parents=True)
            seed.mkdir()
            (data/'Fonts').mkdir()
            shutil.copyfile(RES/(app+'.nro'), folder/(app+'.nro'))
            shutil.copyfile(font,data/'Fonts/times.ttf')
            example = RES/'ru.tsv' if getattr(sys,'frozen',False) else Path(__file__).parents[1]/'desktop/ru.tsv'
            shutil.copyfile(example, data/'ru.example.tsv')
            stage_help(legacy,data)
            if expanded:
                shutil.copyfile(modern,data/'drod5_0.dat')
                for name in ('Cursor.png','hourglass.png','internet.png'):
                    shutil.copyfile(legacy/'Bitmaps'/name,bits/name)
                for hold in (modern.parent/'Homemade').glob('*.hold'):
                    if not hold.is_file() or not hold.stat().st_size:
                        raise ValueError(tr(f'Пустая кампания {hold.name}', f'Empty hold: {hold.name}'))
                    (data/'Homemade').mkdir(exist_ok=True)
                    shutil.copyfile(hold,data/'Homemade'/hold.name)
                if (data/'Homemade').exists():
                    hold_styles.build(data/'Homemade')
            else:
                (data/'drod5_0.dat').write_bytes(base)
                (data/'classic.flag').touch()
                for src in (legacy/'Bitmaps').iterdir():
                    if src.is_file() and src.suffix.lower() in ('.jpg','.png','.bmp','.tim'):
                        shutil.copyfile(src,bits/src.name)
                if (bits/'Clock2.png').is_file():
                    shutil.copyfile(bits/'Clock2.png',bits/'Clock1.png')
                elif not (bits/'Clock1.png').is_file():
                    raise ValueError('KDD: Clock1.png / Clock2.png')
                if (legacy/'Sounds').is_dir():
                    audio.stage(legacy,data)
            for name in ('data.dat','text.dat','hold.dat'):
                shutil.copyfile(legacy/('drod2_0.dat' if name=='hold.dat' else name),seed/name)
            proc = subprocess.run([str(RES/'prepare.exe'),mode,'clean'],cwd=seed,
                                  creationflags=subprocess.CREATE_NO_WINDOW,timeout=120)
            if proc.returncode:
                raise ValueError(tr(f'Проверьте версию и целостность баз KDD (код {proc.returncode}).',
                                    f'Unsupported or damaged KDD database (code {proc.returncode}).'))
            for name in ('text','hold'):
                (seed/(name+'.clean')).replace(seed/(name+'.dat'))
            seed.rename(data/'Initial')
        progress(tr('Упаковка и проверка контрольных сумм…', 'Packing and verifying files...'))
        package(root,apps)
        # Windows rename fails if the destination appeared during conversion.
        root.with_suffix('.zip').rename(target)
    return target


def gui():
    import tkinter as tk
    from tkinter import filedialog, messagebox, ttk
    window = tk.Tk()
    window.title(tr('DROD-NX  •  Подготовка microSD', 'DROD-NX  -  Prepare microSD'))
    window.columnconfigure(0,weight=1)
    pane = ttk.Frame(window,padding=22)
    pane.grid(sticky='ew')
    pane.columnconfigure(0,weight=1)
    ttk.Label(pane,text=tr('Собрать архив для Nintendo Switch', 'Create a Nintendo Switch ZIP'),font=('Segoe UI',15,'bold')).grid(columnspan=2,sticky='w')
    ttk.Label(pane,text=tr('Укажите KDD и заполните одну или обе строки для Classic и Expanded.', 'Select KDD and fill in Classic, Expanded or both.')).grid(columnspan=2,sticky='w',pady=(4,8))
    fields,controls = [],[]
    def browse(i):
        if i==0:
            path=filedialog.askdirectory(title='KDD 2.0.x / Data')
        elif i==3:
            path=filedialog.asksaveasfilename(defaultextension='.zip',initialfile='DROD-NX.zip',filetypes=[('ZIP','*.zip')])
        else:
            path=filedialog.askopenfilename(filetypes=[(tr('База или архив', 'Database or archive'),'*.dat *.zip *.tgz *.tar.gz')] if i==1 else [(tr('База TSS', 'TSS database'),'*.dat')])
        if path:
            fields[i].set(path)
    for i,label in enumerate((tr('KDD  •  RU 2.0.15.1 / EN 2.0.16 (Linux)  •  папка игры', 'KDD  -  RU 2.0.15.1 / EN 2.0.16 (Linux)  -  game folder'),
                              tr('Classic  •  минимальный drod5_0.dat или ZIP с базой', 'Classic  -  small drod5_0.dat or ZIP containing the database'),
                              tr('Expanded  •  Data/drod5_0.dat из The Second Sky', 'Expanded  -  Data/drod5_0.dat from The Second Sky'),
                              tr('Результат  •  новый ZIP на компьютере', 'Output  -  new ZIP on this PC'))):
        ttk.Label(pane,text=label).grid(row=2*i+2,column=0,columnspan=2,sticky='w',pady=(12,3))
        value=tk.StringVar()
        fields.append(value)
        entry=ttk.Entry(pane,textvariable=value,width=68)
        entry.grid(row=2*i+3,column=0,sticky='ew')
        btn=ttk.Button(pane,text=tr('Обзор…', 'Browse...'),command=lambda i=i:browse(i))
        btn.grid(row=2*i+3,column=1,padx=(8,0))
        controls.extend([entry,btn])
    def open_classic():
        if messagebox.askokcancel(tr('База Classic', 'Classic database'),
                tr('Открыть файл Caravel на raw.githubusercontent.com в браузере?\nСохраните drod5_0.dat (431 723 байта) и выберите его в строке Classic.',
                   'Open the Caravel file on raw.githubusercontent.com in your browser?\nSave drod5_0.dat (431,723 bytes), then select it in the Classic row.')):
            try:
                os.startfile(CLASSIC_URL)
            except OSError as exc:
                messagebox.showerror(tr('Не удалось открыть браузер', 'Cannot open browser'),str(exc))
    link=ttk.Button(pane,text=tr('Скачать с GitHub…', 'Get from GitHub...'),command=open_classic)
    link.grid(row=4,column=1,sticky='e',pady=(10,2))
    controls.append(link)
    status=tk.StringVar(value=tr('Исходные файлы и сохранения останутся на месте.', 'Your original files and saves will stay in place.'))
    ttk.Label(pane,textvariable=status).grid(row=10,column=0,sticky='w',pady=(20,0))
    events=queue.Queue()
    def run(values):
        try:
            path=build(*values,progress=lambda msg:events.put(('status',msg)))
            events.put(('ok',str(path)))
        except Exception as exc:
            events.put(('error',str(exc)))
    def poll():
        while not events.empty():
            kind,msg=events.get()
            if kind=='status':
                status.set(msg)
                continue
            for c in controls:
                c.state(['!disabled'])
            window.protocol('WM_DELETE_WINDOW',window.destroy)
            if kind=='ok':
                status.set(tr('Архив проверен.', 'ZIP verified.'))
                messagebox.showinfo(tr('Готово', 'Done'),msg+tr('\n\nРаспакуйте папку switch в корень карты, объединяя папки. Сохраните profile и backups.', '\n\nMerge the switch folder into the root of your card. Keep profile and backups.'))
            else:
                status.set(tr('Архив не создан.', 'ZIP creation failed.'))
                messagebox.showerror(tr('Ошибка подготовки', 'Setup error'),msg)
            return
        window.after(100,poll)
    def start():
        for c in controls:
            c.state(['disabled'])
        window.protocol('WM_DELETE_WINDOW',lambda:messagebox.showinfo(tr('Идёт сборка', 'Working'),tr('Дождитесь завершения сборки.', 'Wait for setup to finish.')))
        threading.Thread(target=run,args=([v.get().strip().strip('"') for v in fields],)).start()
        poll()
    button=ttk.Button(pane,text=tr('Создать ZIP', 'Create ZIP'),command=start)
    button.grid(row=10,column=1,pady=(20,0))
    controls.append(button)
    window.mainloop()


if __name__=='__main__':
    if sys.argv[1:2] in (['--en'], ['--ru']):
        RUSSIAN = sys.argv.pop(1) == '--ru'
    if len(sys.argv)==1:
        gui()
    else:
        parser=argparse.ArgumentParser()
        parser.add_argument('--kdd',required=True)
        parser.add_argument('--classic')
        parser.add_argument('--tss')
        parser.add_argument('--output',required=True)
        args=parser.parse_args()
        try:
            build(**vars(args))
        except Exception as exc:
            if sys.stderr:
                print(exc,file=sys.stderr)
            sys.exit(1)
