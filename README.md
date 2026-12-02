# Sudoku Game — C Language Project

## Talaba haqida

- **F.I.Sh:** [Seytmanov Samad]
- **Guruh:** [ SRM003-2]
- **Fan:** Operatsion tizimlar
- **O'qituvchi:** Bekimmetova Durdona
- **Mavzu:** Sudoku Game — C tilida grafik interfeysli o'yin

## Loyiha haqida

Sudoku Game — C dasturlash tilida ishlab chiqilgan grafik interfeysli mantiqiy o'yin.

Dastur foydalanuvchiga 9×9 Sudoku jadvalini yechish, raqamlarni kiritish, xatolarni kuzatish va o'yin natijalarini saqlash imkonini beradi.

Loyiha Raylib grafik kutubxonasi yordamida yaratilgan.

## Asosiy imkoniyatlar

- 9×9 Sudoku o'yin jadvali.
- Easy, Medium va Hard qiyinlik darajalari.
- 1 dan 9 gacha raqam kiritish.
- Noto'g'ri raqamlarni tekshirish.
- Hint — yordam olish.
- Solve — yechimni ko'rish.
- New Game — yangi o'yin boshlash.
- O'yin vaqtini hisoblash.
- Xatolar va yordamlar statistikasini ko'rsatish.
- Natijalarni faylga saqlash.

## Ishlatilgan texnologiyalar

- C Programming Language
- Raylib Graphics Library
- GCC Compiler
- Visual Studio Code
- Windows 11

## Loyiha tuzilishi

```text
sudoku-game/
│
├── src/
│   └── main.c
│
├── README.md
├── Makefile
└── .gitignore
```

## Dasturni ishga tushirish

Avvalo GCC kompilyatori va Raylib kutubxonasi o'rnatilgan bo'lishi kerak.

Terminalda loyihaning asosiy papkasiga o'ting.

Kompilyatsiya qilish:

```bash
make
```

Dasturni ishga tushirish:

```bash
./sudoku.exe
```

Windows PowerShell uchun:

```powershell
.\sudoku.exe
```

## Boshqaruv

- Sichqoncha — katakni tanlash.
- 1–9 — raqam kiritish.
- Backspace — katakni tozalash.
- N — yangi o'yin.
- H — yordam olish.
- S — Sudoku yechimini ko'rish.

## Maqsad

Ushbu loyihaning maqsadi C dasturlash tilida grafik interfeysli o'yin yaratish, algoritmlar va fayllar bilan ishlashni amaliy o'rganish hamda operatsion tizimlar fanida o'rganilgan tushunchalarni qo'llashdan iborat.