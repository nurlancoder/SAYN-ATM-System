# SAYN ATM System v3.0 💳🏦

**SAYN ATM System — Advanced Electronic Banking System**, C dilində yazılmış, real ATM funksionallığını simulyasiya edən konsol tətbiqidir. v3.0, layihənin tam yenidən qurulmuş, modul strukturlu və istehsalata-hazır (production-grade) versiyasıdır.

![C](https://img.shields.io/badge/language-C11-blue) ![License](https://img.shields.io/badge/license-MIT-green) ![Build](https://img.shields.io/badge/warnings-0-brightgreen) ![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey)

---

## 🆕 v3.0 — Nə dəyişdi?

v2.0 kodu diqqətlə təhlil edildi və aşağıdakı **real bug-lar** tapılıb düzəldildi:

| # | Problem (v2.0) | Həll (v3.0) |
|---|---|---|
| 1 | Rəng yalnız Windows-da işləyirdi (`system("color..")`) — Linux/macOS-da README-də vəd olunan "rəngli interfeys" faktiki işləmirdi | Əsl ANSI escape-kodları + Windows-da `ENABLE_VIRTUAL_TERMINAL_PROCESSING` aktivləşdirilir — **eyni kod bazası, hər üç platformada həqiqi rəng** |
| 2 | `strcpy()` ilə 50 baytlıq bufferə yazma → potensial **buffer overflow** | Hər yerdə `snprintf()` — ölçü həmişə nəzarətdədir |
| 3 | Depozitə yuxarı limit qoyulmamışdı | `ATM_MAX_DEPOSIT` (50 000 AZN) limiti əlavə olundu |
| 4 | `scanf` uğursuz olduqda (EOF / Ctrl+D) proqram sonsuz dövrəyə düşə bilərdi | Bütün oxumalar `read_int()`/`read_amount()` üzərindən keçir, EOF zamanı **təhlükəsiz və idarə olunan şəkildə** dayanır |
| 5 | Yeni PIN köhnə PIN ilə eyni ola bilərdi | Əlavə yoxlama: yeni PIN köhnədən fərqli olmalıdır |
| 6 | Bütün kod tək 615 sətirlik faylda | 7 məntiqi modula bölündü: `main / auth / transactions / ui / utils / color / state` |
| 7 | Qlobal dəyişənlər səpələnmişdi | Bütün mutable data vahid `AtmState` strukturunda cəmləndi |
| 8 | `-Wall -Wextra` ilə compile zamanı xəbərdarlıqlar var idi | `-Wall -Wextra -Wpedantic -Werror -std=c11` ilə **sıfır xəbərdarlıq, sıfır xəta** |
| 9 | Yaddaş təhlükəsizliyi test edilməmişdi | AddressSanitizer + UndefinedBehaviorSanitizer ilə doğrulandı — təmiz nəticə |

## 🆕 v3.1 — Əlavə Təhlükəsizlik və Funksional Yeniliklər

| # | Yenilik | Təsvir |
|---|---|---|
| 1 | **Sesiya Timeout** | 5 dəqiqə fəaliyyətsizlikdən sonra avtomatik çıxış — təhlükəsizlik üçün |
| 2 | **PIN Masking** | PIN giriş zamanı ulduzlarla (*) göstərir — həqiqi təhlükəsizlik |
| 3 | **Güclü PIN Validation** | Zəif PIN-lər (ardıcıq, təkrarlanan, ümumi) qadağan edilir |
| 4 | **Balans Limiti** | Maksimum balans limiti (999,999,999.99 AZN) — overflow qarşısı almaq üçün |
| 5 | **Infinity Protection** | Sonsuz dəyərlər və NaN yoxlaması — əlavə təhlükəsizlik |
| 6 | **Transaction ID Counter** | Unikal transaction ID-lər — daha yaxşı izləmə |
| 7 | **Enhanced UI** | Cari saat göstərilməsi, sesiya warning mesajları |
| 8 | **Cross-platform PIN Input** | Windows və POSIX (Linux/macOS) terminal control |

---

## ✨ Xüsusiyyətlər

- ✅ Çoxdilli dəstək (Azərbaycan / İngilis əsaslı UI)
- ✅ **Həqiqi** cross-platform uyğunluq (Windows / Linux / macOS) — rəng daxil olmaqla
- ✅ Təhlükəsizlik protokolları (PIN yoxlaması, cəhd limiti, kart bloklama)
- ✅ **Sesiya təhlükəsizliyi** (5 dəqiqə timeout, avtomatik çıxış)
- ✅ **PIN masking** (ulduzlarla giriş, cross-platform terminal control)
- ✅ **Güclü PIN validation** (zəif PIN-lərin qarşısının alınması)
- ✅ Əməliyyat tarixçəsi sistemi (son 10 əməliyyat)
- ✅ Gündəlik çıxarış limiti + depozit üst limiti
- ✅ **Balans overflow protection** (maksimum limit yoxlaması)
- ✅ PIN dəyişmə funksiyası (təsdiqləmə + təkrar yoxlama + güclü PIN tələbi)
- ✅ Rəngli, quruluşlu terminal interfeysi (ANSI)
- ✅ Tam giriş validasiyası (mənfi, formatsız, EOF halları daxil)
- ✅ **Real-time saat göstərilməsi** və sesiya warning mesajları
- ✅ Modul arxitektura — asan test və genişləndirmə

---

## 📂 Layihə Strukturu

```
SAYN-ATM-System/
├── include/
│   └── atm.h              # Bütün ictimai tiplər, sabitlər, prototiplər
├── src/
│   ├── main.c              # Giriş nöqtəsi + menyu dövrü
│   ├── auth.c               # PIN autentifikasiyası
│   ├── transactions.c       # Bank əməliyyatları (çıxarma/yatırma/tarixçə/PIN)
│   ├── ui.c                 # Ekran render (header, menyu, footer, animasiya)
│   ├── color.c               # Cross-platform ANSI rəng idarəetməsi
│   ├── utils.c                # Təhlükəsiz giriş oxuma, tarix, ekran təmizləmə
│   └── state.c                # AtmState həyat dövrü
├── Makefile                 # Cross-platform build
├── README.md
├── CHANGELOG.md
└── LICENSE
```

---

## ⚙️ Qurulum və İşlətmə

### 🔹 Linux / macOS

```bash
# GCC quraşdırıldığından əmin olun
sudo apt update && sudo apt install build-essential -y   # Debian/Ubuntu
# və ya: brew install gcc                                 # macOS

make            # tərtib et
make run        # tərtib et + işə sal
./bin/atm       # birbaşa işə salmaq üçün
```

### 🔹 Windows (MinGW / MSYS2)

```bash
# MinGW-w64 quraşdırıldığından əmin olun: https://www.mingw-w64.org
make
bin\atm.exe
```

Manual compile (istənilən platformada):
```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude src/*.c -o atm
```

### 🔹 Təmizləmə
```bash
make clean
```

---

## 🖥️ İstifadəçi Menyusu

```
+------------------------------------------------+
|                  ESAS MENYU                     |
+------------------------------------------------+
|  1 -> Naqdlasdirma (Pul Cixarma)                |
|  2 -> Hesaba Meblag Elave Etmek                 |
|  3 -> Cari Balansi Gostermek                    |
|  4 -> Emeliyyat Tarixcesi                       |
|  5 -> PIN Kodu Deyisdirmek                      |
|  6 -> Sistemden Cixis                           |
+------------------------------------------------+
```

**Standart giriş PIN-i (demo üçün):** `1234`

---

## 🛡️ Təhlükəsizlik Qaydaları

- Maksimum **3** uğursuz PIN cəhdi sonrası kart bloklanır.
- PIN kodu **4 rəqəmli** olmalıdır (1000–9999 aralığında).
- Yeni PIN köhnə PIN ilə **eyni ola bilməz**.
- Gündəlik çıxarış limiti: **5000 AZN**.
- Tək əməliyyatda çıxarma: min **10 AZN**, maks **2000 AZN**.
- Tək əməliyyatda depozit: maks **50 000 AZN**.

> ⚠️ Bu, **təhsil/portfolio məqsədli simulyasiyadır** — real bank sistemi deyil. PIN aşkar mətn (plaintext) şəklində saxlanılır, verilənlər fayla/DB-yə yazılmır, şəbəkə əlaqəsi yoxdur.

---

## 🧪 Keyfiyyət təminatı

Layihə aşağıdakı yoxlamalardan keçib:
- `gcc -std=c11 -Wall -Wextra -Wpedantic -Werror` → **0 xəbərdarlıq, 0 xəta**
- AddressSanitizer + UndefinedBehaviorSanitizer → **təmiz nəticə** (yaddaş sızması/overflow yoxdur)
- Bütün menyu ssenariləri (çıxarma, yatırma, balans, tarixçə, PIN dəyişmə, çıxış, limit aşımı, EOF/formatsız giriş) manual test olunub

---

## 📜 Lisenziya

Bu layihə **MIT License** ilə yayımlanır. Ətraflı: [LICENSE](LICENSE)

## 👨‍💻 Developer

**M.Nurlan**
📧 nurlanmammadli2@gmail.com
🔗 [LinkedIn](https://www.linkedin.com/in/nurlan-m%C9%99mm%C9%99dli-b6a55b308/)
📍 Sumqayıt, Azərbaycan
