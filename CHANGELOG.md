# Changelog

## v3.0 — Peşəkar yenidənqurma (Professional rewrite)

### 🐛 Düzəldilmiş bug-lar
- **Cross-platform rəng**: `system("color XX")` yalnız Windows-da işləyirdi; artıq ANSI escape-kodları + Windows VT100 rejimi ilə hər üç platformada həqiqi rəng dəstəyi var.
- **Buffer overflow riski**: `strcpy()` çağırışları `snprintf()` ilə əvəz olundu.
- **Depozit üst limiti yox idi**: `ATM_MAX_DEPOSIT` sabiti (50 000 AZN) əlavə edildi.
- **Sonsuz dövrə riski**: EOF (Ctrl+D, boru ilə giriş) zamanı `scanf` uğursuz olduqda proqram dayana bilmirdi; indi bütün girişlər `read_int()` / `read_amount()` üzərindən keçir və EOF-da təhlükəsiz çıxır.
- **İstifadə olunmayan dəyişən**: `initialize_system()`-də `ltm` xəbərdarlığı aradan qaldırıldı.
- **Yeni PIN = köhnə PIN** halı bloklanmırdı — indi əlavə yoxlama var.
- **`display_transactions()` switch**-də `default` case yox idi — bütün əməliyyat tipləri üçün mərkəzləşdirilmiş `txn_type_label()` funksiyası əlavə olundu.

### 🏗️ Struktur yenilikləri
- Tək 615 sətirlik fayl → 7 modula bölündü (`main`, `auth`, `transactions`, `ui`, `color`, `utils`, `state`).
- Bütün mutable data vahid `AtmState` strukturu daxilində (qlobal dəyişən yoxdur).
- `Makefile` əlavə olundu — `make`, `make run`, `make clean` (Windows/Linux/macOS avtomatik aşkarlama).

### ✅ Keyfiyyət
- `-Wall -Wextra -Wpedantic -Werror -std=c11` ilə compile: **0 xəbərdarlıq**.
- AddressSanitizer + UndefinedBehaviorSanitizer: **təmiz**.
- Bütün menyu ssenariləri manual test olunub (uğurlu/uğursuz yollar daxil).

---

## v2.0 — Əvvəlki versiya
- İlk çoxfunksiyalı versiya: çoxdilli mesajlar, əməliyyat tarixçəsi, gündəlik limit, PIN dəyişmə.
