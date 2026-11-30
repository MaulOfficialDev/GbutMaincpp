/*
 * ============================================================================
 *  MAUL SMART INVENTORY & STORE SYSTEM v3.0 (DUAL PORTAL: ADMIN & PEMBELI)
 *  100% Kompatibel dengan Dev-C++ (Orwell 5.11 / Embarcadero 6.3 / MinGW64)
 *  Fitur Utama:
 *   - Gerbang Pilih Peran: Mode Pembeli (Self-Checkout) & Mode Admin Gudang
 *   - Portal Pembeli: Katalog Etalase, Keranjang, Voucher Diskon, Multi-Bayar
 *     (Tunai / QRIS / Transfer), Cetak Struk Resmi, & Riwayat Belanja Saya
 *   - Portal Admin: CRUD Barang, Mutasi Stok Masuk/Keluar, Grafik Bar Stok,
 *     Kasir POS, Analisis Modal & Laba, serta Laporan Omzet Real-Time
 * ============================================================================
 */

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <ctime>
#include <cstdlib>
#include <cctype>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

// ============================================================================
// KARAKTER GARIS TABEL PRESISI (CP437 - 1 BYTE = 1 KOLOM PASTI RAPI DI DEV-C++)
// ============================================================================
const char B_TL  = '\xDA'; // ┌
const char B_TR  = '\xBF'; // ┐
const char B_BL  = '\xC0'; // └
const char B_BR  = '\xD9'; // ┘
const char B_H   = '\xC4'; // ─
const char B_V   = '\xB3'; // │
const char B_LT  = '\xC3'; // ├
const char B_RT  = '\xB4'; // ┤
const char B_TT  = '\xC2'; // ┬
const char B_BT  = '\xC1'; // ┴
const char B_CR  = '\xC5'; // ┼

const char D_TL  = '\xC9'; // ╔
const char D_TR  = '\xBB'; // ╗
const char D_BL  = '\xC8'; // ╚
const char D_BR  = '\xBC'; // ╝
const char D_H   = '\xCD'; // ═
const char D_V   = '\xBA'; // ║
const char D_LT  = '\xCC'; // ╠
const char D_RT  = '\xB9'; // ╣

const char SYM_DOT   = '\xFE'; // ■
const char SYM_ARROW = '\xAF'; // »
const char SYM_BLOCK = '\xDB'; // █
const char SYM_SHADE = '\xB0'; // ░

// ============================================================================
// PALET WARNA KONSOLE WINDOWS
// ============================================================================
enum AppColor {
    C_RESET      = 7,
    C_MUTED      = 8,   // Abu-abu gelap (border halus & label sekunder)
    C_BLUE       = 9,   // Biru terang
    C_GREEN      = 10,  // Hijau terang (Stok Aman / Sukses / Rupiah)
    C_CYAN       = 11,  // Cyan terang (Aksen & Kode)
    C_RED        = 12,  // Merah terang (Habis / Error)
    C_MAGENTA    = 13,  // Ungu terang (Voucher / Keranjang)
    C_YELLOW     = 14,  // Kuning emas (Judul / Menipis)
    C_WHITE      = 15,  // Putih bersih (Teks utama)
    C_BG_NAVY    = 31,  // Putih terang di atas latar Biru Navy
    C_BG_GREEN   = 47,  // Putih terang di atas latar Hijau
    C_BG_PURPLE  = 95   // Putih terang di atas latar Ungu
};

void warna(int kodeWarna) {
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)kodeWarna);
#else
    (void)kodeWarna;
#endif
}

void siapkanLayarKonsol() {
#ifdef _WIN32
    SetConsoleOutputCP(437);
    SetConsoleCP(437);
    SetConsoleTitleA("MAUL SMART STORE & INVENTORY v3.0 (Admin & Pembeli)");

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        SMALL_RECT minRect = {0, 0, 79, 24};
        SetConsoleWindowInfo(hOut, TRUE, &minRect);

        COORD bufferBaru = {116, 700};
        SetConsoleScreenBufferSize(hOut, bufferBaru);

        SMALL_RECT ukuranIdeal = {0, 0, 115, 37};
        SetConsoleWindowInfo(hOut, TRUE, &ukuranIdeal);
    }
#endif
}

void bersihkanLayar() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// ============================================================================
// STRUKTUR DATA UTAMA
// ============================================================================
struct Barang {
    string kode;
    string nama;
    string kategori;
    string satuan;
    int stok;
    int stokMin;
    long long hargaModal;
    long long hargaJual;
};

struct ItemKeranjang {
    string kode;
    string nama;
    string satuan;
    int qty;
    long long harga;
    long long subtotal;
};

struct Transaksi {
    string noNota;
    string waktu;
    string namaPembeli;
    string metodeBayar;
    int jmlJenis;
    int totalQty;
    long long subtotal;
    long long diskon;
    long long grandTotal;
};

vector<Barang> gudang;
vector<Transaksi> riwayat;
const string NAMA_FILE_DB = "data_barang_maul.txt";
const string PIN_ADMIN_DEFAULT = "admin123";
int urutKode = 1;
int urutNota = 1;

// ============================================================================
// HELPER FORMAT TEKS & RUPIAH AKUNTANSI (SIMBOL "Rp" SEJAJAR LURUS)
// ============================================================================
string keString(long long angka) {
    ostringstream oss;
    oss << angka;
    return oss.str();
}

string formatAngkaTitik(long long nominal) {
    bool minus = (nominal < 0);
    if (minus) nominal = -nominal;

    string mentah = keString(nominal);
    string hasil = "";
    int cacah = 0;

    for (int i = (int)mentah.length() - 1; i >= 0; --i) {
        hasil = mentah[i] + hasil;
        cacah++;
        if (cacah % 3 == 0 && i != 0) hasil = "." + hasil;
    }
    return minus ? ("-" + hasil) : hasil;
}

string formatRupiah(long long nominal) {
    if (nominal < 0) return "-Rp " + formatAngkaTitik(-nominal);
    return "Rp " + formatAngkaTitik(nominal);
}

string formatSelRupiah(long long nominal, int lebarTotal) {
    string angka = formatAngkaTitik(nominal);
    int ruangAngka = lebarTotal - 3;
    if (ruangAngka < 1) return formatRupiah(nominal);
    if ((int)angka.length() > ruangAngka) {
        return ("Rp " + angka).substr(0, lebarTotal);
    }
    return "Rp " + string(ruangAngka - (int)angka.length(), ' ') + angka;
}

string potong(const string& s, size_t maks) {
    if (s.length() <= maks) return s;
    if (maks <= 2) return s.substr(0, maks);
    return s.substr(0, maks - 2) + "..";
}

string rataKiri(const string& s, size_t lebar) {
    string p = potong(s, lebar);
    if (p.length() < lebar) p += string(lebar - p.length(), ' ');
    return p;
}

string rataKanan(const string& s, size_t lebar) {
    string p = potong(s, lebar);
    if (p.length() < lebar) p = string(lebar - p.length(), ' ') + p;
    return p;
}

string rataTengah(const string& s, size_t lebar) {
    string p = potong(s, lebar);
    if (p.length() >= lebar) return p;
    size_t sisa = lebar - p.length();
    size_t kiri = sisa / 2;
    size_t kanan = sisa - kiri;
    return string(kiri, ' ') + p + string(kanan, ' ');
}

string hurufKecil(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.length(); ++i) r[i] = (char)tolower((unsigned char)r[i]);
    return r;
}

string hurufBesar(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.length(); ++i) r[i] = (char)toupper((unsigned char)r[i]);
    return r;
}

string rapikanSpasi(const string& s) {
    size_t a = 0;
    while (a < s.length() && isspace((unsigned char)s[a])) a++;
    size_t b = s.length();
    while (b > a && isspace((unsigned char)s[b - 1])) b--;
    return s.substr(a, b - a);
}

string ambilWaktu() {
    time_t skrg = time(0);
    tm* t = localtime(&skrg);
    if (!t) return "-";
    char buf[32];
    strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M", t);
    return string(buf);
}

string ulangChar(char c, int n) {
    return (n > 0) ? string(n, c) : "";
}

string kodeOtomatisBaru() {
    while (true) {
        ostringstream oss;
        oss << "BRG-" << setw(3) << setfill('0') << urutKode++;
        string k = oss.str();
        bool ada = false;
        for (size_t i = 0; i < gudang.size(); ++i) {
            if (hurufKecil(gudang[i].kode) == hurufKecil(k)) { ada = true; break; }
        }
        if (!ada) return k;
    }
}

string notaOtomatisBaru() {
    ostringstream oss;
    oss << "INV-" << setw(4) << setfill('0') << urutNota++;
    return oss.str();
}

// ============================================================================
// KOMPONEN DIALOG, PESAN & INPUT TERVALIDASI
// ============================================================================
void kotakPesan(const string& tipe, const string& isi, int warnaTepi) {
    cout << "\n   " << B_TL << ulangChar(B_H, 82) << B_TR << "\n";
    warna(warnaTepi);
    cout << "   " << B_V << " " << rataKiri("[" + tipe + "] " + isi, 80) << " " << B_V << "\n";
    cout << "   " << B_BL << ulangChar(B_H, 82) << B_BR << "\n";
    warna(C_RESET);
}

void judulFormKotak(const string& judul, const string& petunjuk) {
    cout << "\n";
    warna(C_MUTED);
    cout << "   " << B_TL << ulangChar(B_H, 82) << B_TR << "\n";
    cout << "   " << B_V << " ";
    warna(C_YELLOW); cout << SYM_DOT << " " << rataKiri(judul, 78);
    warna(C_MUTED);  cout << " " << B_V << "\n";
    cout << "   " << B_V << " ";
    warna(C_MUTED);  cout << rataKiri(petunjuk, 80);
    cout << " " << B_V << "\n";
    cout << "   " << B_BL << ulangChar(B_H, 82) << B_BR << "\n\n";
    warna(C_RESET);
}

void tungguEnter() {
    cout << "\n   ";
    warna(C_BG_NAVY);
    cout << " ENTER ";
    warna(C_MUTED);
    cout << " Tekan tombol Enter untuk melanjutkan...";
    warna(C_RESET);
    string s;
    getline(cin, s);
}

string bacaTeks(const string& label, bool bolehKosong = false) {
    while (true) {
        warna(C_CYAN);
        cout << "   " << SYM_ARROW << " " << left << setw(30) << label << ": ";
        warna(C_WHITE);
        string input;
        if (!getline(cin, input)) exit(0);
        input = rapikanSpasi(input);
        if (!bolehKosong && input.empty()) {
            warna(C_RED);
            cout << "     [!] Kolom ini tidak boleh kosong.\n";
            warna(C_RESET);
            continue;
        }
        warna(C_RESET);
        return input;
    }
}

long long bacaAngka(const string& label, long long batasMin, long long batasMaks) {
    while (true) {
        warna(C_CYAN);
        cout << "   " << SYM_ARROW << " " << left << setw(30) << label << ": ";
        warna(C_WHITE);
        string input;
        if (!getline(cin, input)) exit(0);
        input = rapikanSpasi(input);

        if (input.empty()) {
            warna(C_RED);
            cout << "     [!] Masukkan angka terlebih dahulu.\n";
            continue;
        }

        string bersih = "";
        for (size_t i = 0; i < input.length(); ++i) {
            if (input[i] != '.' && input[i] != ',') bersih += input[i];
        }

        istringstream iss(bersih);
        long long nilai = 0;
        char sisa;
        if (!(iss >> nilai) || (iss >> sisa)) {
            warna(C_RED);
            cout << "     [!] Input harus berupa angka yang valid.\n";
            continue;
        }
        if (nilai < batasMin || nilai > batasMaks) {
            warna(C_RED);
            cout << "     [!] Masukkan nilai antara " << batasMin << " s/d " << formatAngkaTitik(batasMaks) << ".\n";
            continue;
        }
        warna(C_RESET);
        return nilai;
    }
}

int cariBarang(const string& kunci) {
    for (size_t i = 0; i < gudang.size(); ++i) {
        if (hurufKecil(gudang[i].kode) == hurufKecil(kunci)) return (int)i;
    }
    istringstream iss(kunci);
    int no = 0;
    char ekstra;
    if ((iss >> no) && !(iss >> ekstra)) {
        if (no >= 1 && no <= (int)gudang.size()) return no - 1;
    }
    return -1;
}

// ============================================================================
// DATABASE FILE & DATA CONTOH AWAL
// ============================================================================
Barang buatBarang(const string& k, const string& n, const string& kat,
                  const string& sat, int stk, int sMin, long long hM, long long hJ) {
    Barang b;
    b.kode = k; b.nama = n; b.kategori = kat; b.satuan = sat;
    b.stok = stk; b.stokMin = sMin; b.hargaModal = hM; b.hargaJual = hJ;
    return b;
}

void muatDataContoh() {
    gudang.clear();
    gudang.push_back(buatBarang("BRG-001", "Laptop ASUS VivoBook 14", "Elektronik", "Unit",  8,  3, 6800000, 7650000));
    gudang.push_back(buatBarang("BRG-002", "Mechanical Keyboard RGB", "Aksesoris",  "Pcs",  24,  5,  285000,  375000));
    gudang.push_back(buatBarang("BRG-003", "Wireless Mouse Gaming",   "Aksesoris",  "Pcs",  35,  5,  120000,  175000));
    gudang.push_back(buatBarang("BRG-004", "Monitor LG IPS 24 Inch",  "Elektronik", "Unit",  4,  5, 1550000, 1850000));
    gudang.push_back(buatBarang("BRG-005", "Flashdisk Sandisk 64GB",  "Storage",    "Pcs",  50, 10,   62000,   89000));
    gudang.push_back(buatBarang("BRG-006", "SSD NVMe Samsung 1TB",    "Storage",    "Pcs",   3,  5, 1050000, 1290000));
    gudang.push_back(buatBarang("BRG-007", "Headset Gaming Surround", "Audio",      "Pcs",   0,  4,  210000,  295000));
    gudang.push_back(buatBarang("BRG-008", "Kabel HDMI 2.1 Ultra HD", "Aksesoris",  "Pcs",  42,  8,   45000,   75000));
    urutKode = 9;
}

void simpanDatabase() {
    ofstream f(NAMA_FILE_DB.c_str());
    if (!f.is_open()) return;
    for (size_t i = 0; i < gudang.size(); ++i) {
        const Barang& b = gudang[i];
        f << b.kode << "|" << b.nama << "|" << b.kategori << "|" << b.satuan << "|"
          << b.stok << "|" << b.stokMin << "|" << b.hargaModal << "|" << b.hargaJual << "\n";
    }
    f.close();
}

bool bacaDatabase() {
    ifstream f(NAMA_FILE_DB.c_str());
    if (!f.is_open()) return false;
    gudang.clear();
    string baris;
    while (getline(f, baris)) {
        baris = rapikanSpasi(baris);
        if (baris.empty()) continue;
        vector<string> kol;
        stringstream ss(baris);
        string item;
        while (getline(ss, item, '|')) kol.push_back(item);
        if (kol.size() >= 8) {
            Barang b;
            b.kode = kol[0]; b.nama = kol[1]; b.kategori = kol[2]; b.satuan = kol[3];
            b.stok = atoi(kol[4].c_str());
            b.stokMin = atoi(kol[5].c_str());
            istringstream im(kol[6]), ij(kol[7]);
            im >> b.hargaModal;
            ij >> b.hargaJual;
            gudang.push_back(b);
            urutKode++;
        }
    }
    f.close();
    return !gudang.empty();
}

// ============================================================================
// HEADER BERSAMA & CETAK STRUK RESMI (DIPAKAI ADMIN MAUPUN PEMBELI)
// ============================================================================
void renderHeader(const string& subJudul, int bgBadge = C_BG_NAVY) {
    // Lebar total simetris = 110 karakter + 2 spasi margin = 112
    warna(C_CYAN);
    cout << "  " << D_TL << ulangChar(D_H, 108) << D_TR << "\n";

    cout << "  " << D_V;
    warna(bgBadge);
    string judulKiri = string("  ") + SYM_DOT + " MAUL SMART STORE & INVENTORY SYSTEM v3.0";
    string jamKanan  = ambilWaktu() + "  ";
    cout << rataKiri(judulKiri, 74) << rataKanan(jamKanan, 34);
    warna(C_CYAN);
    cout << D_V << "\n";

    cout << "  " << D_V;
    warna(C_MUTED);
    cout << "  " << rataKiri("Sistem Terpadu Gudang Admin & Belanja Pelanggan Real-Time", 68);
    warna(C_YELLOW);
    cout << rataKanan("[ " + subJudul + " ]  ", 38);
    warna(C_CYAN);
    cout << D_V << "\n";

    cout << "  " << D_BL << ulangChar(D_H, 108) << D_BR << "\n";
    warna(C_RESET);
}

void cetakStrukModern(const Transaksi& trx, const vector<ItemKeranjang>& keranjang,
                      long long bayar, const string& kodeVoucher) {
    cout << "\n";
    warna(C_CYAN);
    cout << "      " << D_TL << ulangChar(D_H, 66) << D_TR << "\n";
    cout << "      " << D_V;
    warna(C_BG_NAVY);
    cout << rataTengah("MAUL OFFICIAL STORE - STRUK RESMI PEMBELIAN", 66);
    warna(C_CYAN);
    cout << D_V << "\n";
    cout << "      " << D_LT << ulangChar(D_H, 66) << D_RT << "\n";

    warna(C_CYAN);  cout << "      " << D_V << "  ";
    warna(C_MUTED); cout << "No. Nota : "; warna(C_YELLOW); cout << rataKiri(trx.noNota, 20);
    warna(C_MUTED); cout << "Tanggal : ";  warna(C_WHITE);  cout << rataKiri(trx.waktu, 23);
    warna(C_CYAN);  cout << D_V << "\n";

    warna(C_CYAN);  cout << "      " << D_V << "  ";
    warna(C_MUTED); cout << "Pembeli  : "; warna(C_GREEN);  cout << rataKiri(trx.namaPembeli, 20);
    warna(C_MUTED); cout << "Metode  : ";  warna(C_CYAN);   cout << rataKiri(trx.metodeBayar, 23);
    warna(C_CYAN);  cout << D_V << "\n";

    cout << "      " << D_V << "  " << ulangChar(B_H, 62) << "  " << D_V << "\n";
    cout << "      " << D_V << "  ";
    warna(C_CYAN);
    cout << rataKiri("Nama Produk", 26) << " "
         << rataKanan("Qty", 5) << "  "
         << rataKanan("Harga", 13) << "  "
         << rataKanan("Jumlah", 13);
    warna(C_CYAN);  cout << "  " << D_V << "\n";
    cout << "      " << D_V << "  " << ulangChar(B_H, 62) << "  " << D_V << "\n";

    for (size_t i = 0; i < keranjang.size(); ++i) {
        const ItemKeranjang& k = keranjang[i];
        warna(C_CYAN);  cout << "      " << D_V << "  ";
        warna(C_WHITE); cout << rataKiri(k.nama, 26) << " ";
        warna(C_YELLOW);cout << rataKanan(keString(k.qty), 5) << "  ";
        warna(C_MUTED); cout << formatSelRupiah(k.harga, 13) << "  ";
        warna(C_GREEN); cout << formatSelRupiah(k.subtotal, 13);
        warna(C_CYAN);  cout << "  " << D_V << "\n";
    }

    cout << "      " << D_V << "  " << ulangChar(B_H, 62) << "  " << D_V << "\n";

    cout << "      " << D_V << "  ";
    warna(C_MUTED); cout << rataKiri("Total Barang Dibeli", 44);
    warna(C_WHITE); cout << rataKanan(keString(trx.jmlJenis) + " Jenis (" + keString(trx.totalQty) + " Unit)", 18);
    warna(C_CYAN);  cout << "  " << D_V << "\n";

    cout << "      " << D_V << "  ";
    warna(C_MUTED); cout << rataKiri("Subtotal Belanja", 48);
    warna(C_WHITE); cout << formatSelRupiah(trx.subtotal, 14);
    warna(C_CYAN);  cout << "  " << D_V << "\n";

    if (trx.diskon > 0) {
        string infoDisc = kodeVoucher.empty() ? "Potongan Diskon Promo" : ("Potongan Promo & Voucher (" + kodeVoucher + ")");
        cout << "      " << D_V << "  ";
        warna(C_YELLOW); cout << rataKiri(infoDisc, 48) << formatSelRupiah(trx.diskon, 14);
        warna(C_CYAN);   cout << "  " << D_V << "\n";
    }

    cout << "      " << D_V << "  " << ulangChar(D_H, 62) << "  " << D_V << "\n";
    cout << "      " << D_V << "  ";
    warna(C_GREEN); cout << rataKiri("TOTAL PEMBAYARAN AKHIR", 48) << formatSelRupiah(trx.grandTotal, 14);
    warna(C_CYAN);  cout << "  " << D_V << "\n";

    cout << "      " << D_V << "  ";
    warna(C_WHITE); cout << rataKiri("Nominal Dibayarkan (" + trx.metodeBayar + ")", 48) << formatSelRupiah(bayar, 14);
    warna(C_CYAN);  cout << "  " << D_V << "\n";

    cout << "      " << D_V << "  ";
    warna(C_YELLOW); cout << rataKiri("Uang Kembalian", 48) << formatSelRupiah(bayar - trx.grandTotal, 14);
    warna(C_CYAN);   cout << "  " << D_V << "\n";

    cout << "      " << D_LT << ulangChar(D_H, 66) << D_RT << "\n";
    cout << "      " << D_V;
    warna(C_GREEN); cout << rataTengah("TERIMA KASIH TELAH BERBELANJA DI MAUL OFFICIAL STORE!", 66);
    warna(C_CYAN);  cout << D_V << "\n";
    cout << "      " << D_BL << ulangChar(D_H, 66) << D_BR << "\n";
    warna(C_RESET);
}

// Tabel Riwayat Bersama (bisa filter khusus 1 pembeli atau tampilkan semua untuk Admin)
void tampilkanTabelRiwayat(const vector<Transaksi>& listData, const string& judul) {
    cout << "\n  ";
    warna(C_YELLOW);
    cout << SYM_ARROW << " " << judul << " (" << listData.size() << " Nota)\n";

    // Lebar 8 kolom simetris = 110 karakter + 2 spasi margin = 112
    // w[8] = {4, 11, 18, 18, 10, 9, 15, 16} -> jumlah 101 + 9 garis vertikal = 110!
    const int w[8] = {4, 11, 18, 18, 10, 9, 15, 16};
    warna(C_MUTED);
    cout << "  " << B_TL;
    for (int i = 0; i < 8; ++i) cout << ulangChar(B_H, w[i]) << (i < 7 ? B_TT : B_TR);
    cout << "\n  " << B_V;

    warna(C_BG_NAVY);
    cout << " " << rataTengah("No", 2) << " " << B_V
         << " " << rataKiri("No. Nota", 9) << " " << B_V
         << " " << rataKiri("Waktu Transaksi", 16) << " " << B_V
         << " " << rataKiri("Nama Pembeli", 16) << " " << B_V
         << " " << rataTengah("Metode", 8) << " " << B_V
         << " " << rataKanan("Jumlah", 7) << " " << B_V
         << " " << rataKanan("Diskon", 13) << " " << B_V
         << " " << rataKanan("Total Bayar", 14) << " ";
    warna(C_MUTED);
    cout << B_V << "\n  " << B_LT;
    for (int i = 0; i < 8; ++i) cout << ulangChar(B_H, w[i]) << (i < 7 ? B_CR : B_RT);
    cout << "\n";

    if (listData.empty()) {
        cout << "  " << B_V;
        warna(C_MUTED);
        cout << rataTengah("Belum ada data transaksi pada daftar ini.", 108);
        cout << B_V << "\n  " << B_BL;
        for (int i = 0; i < 8; ++i) cout << ulangChar(B_H, w[i]) << (i < 7 ? B_BT : B_BR);
        cout << "\n";
        warna(C_RESET);
        return;
    }

    long long totalOmzet = 0;
    int totalUnit = 0;
    for (size_t i = 0; i < listData.size(); ++i) {
        const Transaksi& t = listData[i];
        totalOmzet += t.grandTotal;
        totalUnit  += t.totalQty;

        warna(C_MUTED);  cout << "  " << B_V << " " << rataKanan(keString((long long)(i + 1)), 2) << " " << B_V << " ";
        warna(C_CYAN);   cout << rataKiri(t.noNota, 9);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(C_MUTED);  cout << rataKiri(t.waktu, 16);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(C_WHITE);  cout << rataKiri(t.namaPembeli, 16);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(C_CYAN);   cout << rataTengah(t.metodeBayar, 8);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(C_WHITE);  cout << rataKanan(keString(t.totalQty) + " Unit", 7);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(C_YELLOW); cout << formatSelRupiah(t.diskon, 13);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(C_GREEN);  cout << formatSelRupiah(t.grandTotal, 14);
        warna(C_MUTED);  cout << " " << B_V << "\n";
    }

    // Gabung kolom 1..5 -> 4+1+11+1+18+1+18+1+10 = 65 karakter dalam
    cout << "  " << B_LT
         << ulangChar(B_H, 4) << B_BT << ulangChar(B_H, 11) << B_BT
         << ulangChar(B_H, 18) << B_BT << ulangChar(B_H, 18) << B_BT
         << ulangChar(B_H, 10) << B_CR << ulangChar(B_H, 9)  << B_CR
         << ulangChar(B_H, 15) << B_CR << ulangChar(B_H, 16) << B_RT << "\n";

    cout << "  " << B_V << " ";
    warna(C_YELLOW); cout << rataKiri("TOTAL AKUMULASI TRANSAKSI", 63);
    warna(C_MUTED);  cout << " " << B_V << " ";
    warna(C_WHITE);  cout << rataKanan(keString(totalUnit) + " Unit", 7);
    warna(C_MUTED);  cout << " " << B_V << " ";
    warna(C_CYAN);   cout << rataKanan("GRAND TOTAL :", 13);
    warna(C_MUTED);  cout << " " << B_V << " ";
    warna(C_GREEN);  cout << formatSelRupiah(totalOmzet, 14);
    warna(C_MUTED);  cout << " " << B_V << "\n";

    cout << "  " << B_BL
         << ulangChar(B_H, 65) << B_BT << ulangChar(B_H, 9)  << B_BT
         << ulangChar(B_H, 15) << B_BT << ulangChar(B_H, 16) << B_BR << "\n";
    warna(C_RESET);
}

// ============================================================================
// ===========================  PORTAL 1: PEMBELI  ============================
// ============================================================================
void garisEtalasePembeli(char kiri, char tengah, char kanan) {
    // 8 Kolom khusus pembeli (tanpa harga modal!): {5, 10, 29, 14, 8, 7, 14, 14} = 101 + 9 = 110!
    const int w[8] = {5, 10, 29, 14, 8, 7, 14, 14};
    warna(C_MUTED);
    cout << "  " << kiri;
    for (int i = 0; i < 8; ++i) cout << ulangChar(B_H, w[i]) << (i < 7 ? tengah : kanan);
    cout << "\n";
    warna(C_RESET);
}

void renderEtalasePembeli(const vector<Barang>& listProduk, const string& judulEtalase) {
    cout << "\n  ";
    warna(C_GREEN);
    cout << SYM_ARROW << " " << judulEtalase << " ";
    warna(C_MUTED);
    cout << "(" << listProduk.size() << " produk ditampilkan)\n";

    garisEtalasePembeli(B_TL, B_TT, B_TR);

    warna(C_MUTED); cout << "  " << B_V;
    warna(C_BG_GREEN);
    cout << " " << rataTengah("No", 3) << " " << B_V
         << " " << rataKiri("Kode", 8) << " " << B_V
         << " " << rataKiri("Nama Produk", 27) << " " << B_V
         << " " << rataKiri("Kategori", 12) << " " << B_V
         << " " << rataTengah("Satuan", 6) << " " << B_V
         << " " << rataKanan("Stok", 5) << " " << B_V
         << " " << rataKanan("Harga Satuan", 12) << " " << B_V
         << " " << rataTengah("Ketersediaan", 12) << " ";
    warna(C_MUTED); cout << B_V << "\n";

    garisEtalasePembeli(B_LT, B_CR, B_RT);

    if (listProduk.empty()) {
        warna(C_MUTED); cout << "  " << B_V;
        warna(C_YELLOW);cout << rataTengah("Produk yang Anda cari belum tersedia di etalase toko.", 108);
        warna(C_MUTED); cout << B_V << "\n";
        garisEtalasePembeli(B_BL, B_BT, B_BR);
        return;
    }

    for (size_t i = 0; i < listProduk.size(); ++i) {
        const Barang& b = listProduk[i];
        string infoReady = string(1, SYM_DOT) + " TERSEDIA  ";
        int wStok = C_GREEN;
        if (b.stok == 0) {
            infoReady = string(1, SYM_DOT) + " STOK HABIS";
            wStok = C_RED;
        } else if (b.stok <= b.stokMin) {
            infoReady = string(1, SYM_DOT) + " SISA DIKIT";
            wStok = C_YELLOW;
        }

        warna(C_MUTED); cout << "  " << B_V << " ";
        warna(C_WHITE); cout << rataKanan(keString((long long)(i + 1)), 3);
        warna(C_MUTED); cout << " " << B_V << " ";
        warna(C_CYAN);  cout << rataKiri(b.kode, 8);
        warna(C_MUTED); cout << " " << B_V << " ";
        warna(C_WHITE); cout << rataKiri(b.nama, 27);
        warna(C_MUTED); cout << " " << B_V << " ";
        warna(C_MUTED); cout << rataKiri(b.kategori, 12);
        warna(C_MUTED); cout << " " << B_V << " ";
        warna(C_MUTED); cout << rataTengah(b.satuan, 6);
        warna(C_MUTED); cout << " " << B_V << " ";
        warna(wStok);   cout << rataKanan(keString(b.stok), 5);
        warna(C_MUTED); cout << " " << B_V << " ";
        warna(C_GREEN); cout << formatSelRupiah(b.hargaJual, 12);
        warna(C_MUTED); cout << " " << B_V << " ";
        warna(wStok);   cout << rataKiri(infoReady, 12);
        warna(C_MUTED); cout << " " << B_V << "\n";
    }

    garisEtalasePembeli(B_BL, B_BT, B_BR);
    warna(C_RESET);
}

void renderKartuPembeli(const string& namaPembeli, const vector<ItemKeranjang>& keranjang, const string& voucherAktif) {
    int produkReady = 0;
    for (size_t i = 0; i < gudang.size(); ++i) {
        if (gudang[i].stok > 0) produkReady++;
    }

    int unitKeranjang = 0;
    long long subKeranjang = 0;
    for (size_t i = 0; i < keranjang.size(); ++i) {
        unitKeranjang += keranjang[i].qty;
        subKeranjang  += keranjang[i].subtotal;
    }

    int pesananSaya = 0;
    for (size_t i = 0; i < riwayat.size(); ++i) {
        if (hurufKecil(riwayat[i].namaPembeli) == hurufKecil(namaPembeli)) pesananSaya++;
    }

    string atap  = string(1, B_TL) + ulangChar(B_H, 24) + string(1, B_TR);
    string dasar = string(1, B_BL) + ulangChar(B_H, 24) + string(1, B_BR);

    warna(C_MUTED);
    cout << "  " << atap << "  " << atap << "  " << atap << "  " << atap << "\n";

    cout << "  " << B_V << " "; warna(C_GREEN);   cout << SYM_DOT << " " << rataKiri("PROFIL PELANGGAN", 20);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";
    warna(C_CYAN);  cout << SYM_DOT << " " << rataKiri("PRODUK SIAP BELI", 20);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";
    warna(C_YELLOW);cout << SYM_DOT << " " << rataKiri("ISI KERANJANG SAYA", 20);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";
    warna(C_MAGENTA);cout<< SYM_DOT << " " << rataKiri("VOUCHER & PROMO AKTIF", 20);
    warna(C_MUTED); cout << " " << B_V << "\n";

    cout << "  " << B_V << " "; warna(C_WHITE); cout << rataKiri(namaPembeli, 22);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";
    warna(C_WHITE); cout << rataKiri(keString(produkReady) + " dari " + keString((long long)gudang.size()) + " Produk", 22);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";
    warna(C_GREEN); cout << rataKiri(formatRupiah(subKeranjang), 22);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";
    warna(voucherAktif.empty() ? C_YELLOW : C_GREEN);
    cout << rataKiri(voucherAktif.empty() ? "Kode: MAUL10 / HEMAT50" : ("Aktif: " + voucherAktif), 22);
    warna(C_MUTED); cout << " " << B_V << "\n";

    cout << "  " << B_V << " "; warna(C_MUTED); cout << rataKiri("Riwayat : " + keString(pesananSaya) + " Pesanan", 22);
    cout << " " << B_V << "  " << B_V << " ";   cout << rataKiri("Harga Resmi Terbaik", 22);
    cout << " " << B_V << "  " << B_V << " ";
    warna(C_CYAN);  cout << rataKiri(keString((long long)keranjang.size()) + " Jenis (" + keString(unitKeranjang) + " Barang)", 22);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";
    cout << rataKiri("Grosir >=1Jt Diskon 5%", 22) << " " << B_V << "\n";

    cout << "  " << dasar << "  " << dasar << "  " << dasar << "  " << dasar << "\n";
    warna(C_RESET);
}

void renderMenuPembeli() {
    string atap  = string(1, B_TL) + ulangChar(B_H, 52) + string(1, B_TR);
    string sekat = string(1, B_LT) + ulangChar(B_H, 52) + string(1, B_RT);
    string dasar = string(1, B_BL) + ulangChar(B_H, 52) + string(1, B_BR);

    cout << "\n";
    warna(C_MUTED);
    cout << "  " << atap << "  " << atap << "\n";

    cout << "  " << B_V << " ";
    warna(C_GREEN);  cout << SYM_DOT << " " << rataKiri("MENU BELANJA & KERANJANG SAYA", 48);
    warna(C_MUTED);  cout << " " << B_V << "  " << B_V << " ";
    warna(C_MAGENTA);cout << SYM_DOT << " " << rataKiri("VOUCHER, PEMBAYARAN & AKUN", 48);
    warna(C_MUTED);  cout << " " << B_V << "\n";

    cout << "  " << sekat << "  " << sekat << "\n";

    const char* kKiri[4]  = {"[1]", "[2]", "[3]", "[4]"};
    const char* tKiri[4]  = {
        "Pilih & Tambah Barang ke Keranjang",
        "Lihat / Ubah / Hapus Isi Keranjang Saya",
        "Cari Produk / Urutkan Harga Termurah",
        "Masukkan Kode Voucher Promo (MAUL10/HEMAT50)"
    };
    const char* kKanan[4] = {"[5]", "[6]", "[7]", "[0]"};
    const char* tKanan[4] = {
        "Checkout Sekarang & Cetak Struk Pembelian",
        "Lihat Riwayat Nota Pembelian Saya",
        "Ganti Nama Pembeli",
        "Keluar ke Menu Pilih Peran (Admin / Pembeli)"
    };

    for (int i = 0; i < 4; ++i) {
        warna(C_MUTED); cout << "  " << B_V << "  ";
        warna(C_GREEN); cout << kKiri[i] << " ";
        warna(C_WHITE); cout << rataKiri(tKiri[i], 45);
        warna(C_MUTED); cout << " " << B_V << "  " << B_V << "  ";

        if (i == 0) warna(C_YELLOW);
        else if (i == 3) warna(C_RED);
        else warna(C_CYAN);
        cout << kKanan[i] << " ";

        if (i == 0) warna(C_GREEN);
        else if (i == 3) warna(C_MUTED);
        else warna(C_WHITE);
        cout << rataKiri(tKanan[i], 45);
        warna(C_MUTED); cout << " " << B_V << "\n";
    }

    cout << "  " << dasar << "  " << dasar << "\n";
    warna(C_RESET);
}

long long hitungDiskonPembeli(long long subtotal, const string& voucher) {
    long long potGrosir = (subtotal >= 1000000LL) ? (subtotal * 5 / 100) : 0;
    long long potVoucher = 0;
    if (voucher == "MAUL10") {
        potVoucher = subtotal * 10 / 100;
    } else if (voucher == "HEMAT50" && subtotal >= 500000LL) {
        potVoucher = 50000LL;
    }
    long long totalPot = potGrosir + potVoucher;
    if (totalPot > subtotal) totalPot = subtotal;
    return totalPot;
}

void tampilkanKotakKeranjangPembeli(const vector<ItemKeranjang>& keranjang, const string& voucher) {
    cout << "\n  ";
    warna(C_MAGENTA);
    cout << SYM_ARROW << " RINCIAN KERANJANG BELANJA SAYA\n";
    warna(C_MUTED);
    cout << "  " << B_TL << ulangChar(B_H, 108) << B_TR << "\n";

    if (keranjang.empty()) {
        cout << "  " << B_V;
        warna(C_MUTED);
        cout << rataTengah("Keranjang belanja Anda masih kosong. Pilih menu [1] untuk mulai berbelanja.", 108);
        cout << B_V << "\n  " << B_BL << ulangChar(B_H, 108) << B_BR << "\n";
        warna(C_RESET);
        return;
    }

    long long subtotal = 0;
    for (size_t i = 0; i < keranjang.size(); ++i) {
        subtotal += keranjang[i].subtotal;
        warna(C_MUTED); cout << "  " << B_V << "  ";
        warna(C_CYAN);  cout << setw(2) << (i + 1) << ". ";
        warna(C_WHITE); cout << rataKiri("[" + keranjang[i].kode + "] " + keranjang[i].nama, 56) << " ";
        warna(C_YELLOW);cout << rataKanan(keString(keranjang[i].qty) + " " + keranjang[i].satuan, 10) << " x ";
        warna(C_MUTED); cout << formatSelRupiah(keranjang[i].harga, 13) << " = ";
        warna(C_GREEN); cout << formatSelRupiah(keranjang[i].subtotal, 14);
        warna(C_MUTED); cout << "  " << B_V << "\n";
    }

    long long pot = hitungDiskonPembeli(subtotal, voucher);
    long long bersih = subtotal - pot;

    cout << "  " << B_LT << ulangChar(B_H, 108) << B_RT << "\n";
    if (pot > 0) {
        cout << "  " << B_V << "  ";
        warna(C_YELLOW);
        cout << rataKiri("POTONGAN DISKON PROMO / VOUCHER " + (voucher.empty() ? string("(GROSIR 5%)") : ("(" + voucher + ")")), 90)
             << formatSelRupiah(pot, 14);
        warna(C_MUTED); cout << "  " << B_V << "\n";
    }
    cout << "  " << B_V << "  ";
    warna(C_GREEN);
    cout << rataKiri("ESTIMASI TOTAL BAYAR KERANJANG", 90) << formatSelRupiah(bersih, 14);
    warna(C_MUTED); cout << "  " << B_V << "\n";
    cout << "  " << B_BL << ulangChar(B_H, 108) << B_BR << "\n";
    warna(C_RESET);
}

bool urutMurahDulu(const Barang& a, const Barang& b) { return a.hargaJual < b.hargaJual; }
bool urutMahalDulu(const Barang& a, const Barang& b) { return a.hargaJual > b.hargaJual; }

void jalankanPortalPembeli() {
    bersihkanLayar();
    renderHeader("PORTAL PELANGGAN / PEMBELI", C_BG_GREEN);
    judulFormKotak(
        "SELAMAT DATANG DI MAUL OFFICIAL STORE!",
        "Masukkan nama Anda untuk pencatatan struk belanja (Tekan ENTER untuk 'Pelanggan Umum')"
    );
    string namaPembeli = bacaTeks("Nama Pembeli [Pelanggan Umum]", true);
    if (namaPembeli.empty()) namaPembeli = "Pelanggan Umum";

    vector<ItemKeranjang> keranjang;
    string voucherAktif = "";

    while (true) {
        bersihkanLayar();
        renderHeader("ETALASE BELANJA PEMBELI", C_BG_GREEN);
        renderKartuPembeli(namaPembeli, keranjang, voucherAktif);
        renderEtalasePembeli(gudang, "KATALOG PRODUK RESMI MAUL STORE");
        renderMenuPembeli();

        cout << "\n";
        int aksi = (int)bacaAngka("Pilih Menu Pembeli [0 - 7]", 0, 7);

        if (aksi == 0) {
            if (!keranjang.empty()) {
                string konf = bacaTeks("Keranjang belum dibayar! Batalkan isi keranjang & keluar? (Y/N)");
                if (konf != "Y" && konf != "y") continue;
                for (size_t i = 0; i < keranjang.size(); ++i) {
                    int idx = cariBarang(keranjang[i].kode);
                    if (idx != -1) gudang[idx].stok += keranjang[i].qty;
                }
                keranjang.clear();
            }
            return;
        }
        else if (aksi == 1) {
            // Tambah barang ke keranjang (bisa berulang kali sampai ketik 0)
            while (true) {
                bersihkanLayar();
                renderHeader("TAMBAH KE KERANJANG BELANJA", C_BG_GREEN);
                renderEtalasePembeli(gudang, "PILIH PRODUK YANG INGIN DIBELI");
                tampilkanKotakKeranjangPembeli(keranjang, voucherAktif);

                cout << "\n";
                string pilih = bacaTeks("Nomor / Kode Produk (0 selesai pilih)");
                if (pilih == "0") break;

                int idx = cariBarang(pilih);
                if (idx == -1) {
                    kotakPesan("TIDAK DITEMUKAN", "Nomor atau kode produk tersebut tidak tersedia.", C_RED);
                    tungguEnter();
                    continue;
                }

                Barang& b = gudang[idx];
                if (b.stok <= 0) {
                    kotakPesan("STOK HABIS", "Maaf, produk '" + b.nama + "' sedang kehabisan stok.", C_RED);
                    tungguEnter();
                    continue;
                }

                int qty = (int)bacaAngka("Jumlah Beli '" + potong(b.nama, 15) + "' (Maks " + keString(b.stok) + ")", 1, b.stok);
                b.stok -= qty;

                bool ada = false;
                for (size_t i = 0; i < keranjang.size(); ++i) {
                    if (keranjang[i].kode == b.kode) {
                        keranjang[i].qty += qty;
                        keranjang[i].subtotal = (long long)keranjang[i].qty * keranjang[i].harga;
                        ada = true;
                        break;
                    }
                }
                if (!ada) {
                    ItemKeranjang ik;
                    ik.kode = b.kode; ik.nama = b.nama; ik.satuan = b.satuan;
                    ik.qty = qty; ik.harga = b.hargaJual;
                    ik.subtotal = (long long)qty * b.hargaJual;
                    keranjang.push_back(ik);
                }
            }
        }
        else if (aksi == 2) {
            // Kelola keranjang saya (lihat / hapus 1 item / kosongkan)
            bersihkanLayar();
            renderHeader("KERANJANG BELANJA SAYA", C_BG_GREEN);
            tampilkanKotakKeranjangPembeli(keranjang, voucherAktif);

            if (keranjang.empty()) {
                tungguEnter();
                continue;
            }

            cout << "\n";
            warna(C_WHITE);
            cout << "     [1] Hapus Salah Satu Barang dari Keranjang\n";
            cout << "     [2] Kosongkan Seluruh Isi Keranjang\n";
            cout << "     [0] Kembali ke Etalase\n\n";
            warna(C_RESET);

            int sub = (int)bacaAngka("Pilih Aksi Keranjang [0 - 2]", 0, 2);
            if (sub == 1) {
                int noHapus = (int)bacaAngka("Nomor Urut Item di Keranjang (1 - " + keString((long long)keranjang.size()) + ")", 1, (long long)keranjang.size());
                ItemKeranjang it = keranjang[noHapus - 1];
                int idxGudang = cariBarang(it.kode);
                if (idxGudang != -1) gudang[idxGudang].stok += it.qty;
                keranjang.erase(keranjang.begin() + (noHapus - 1));
                kotakPesan("DIHAPUS", "'" + it.nama + "' dikeluarkan dari keranjang & stok dikembalikan.", C_YELLOW);
                tungguEnter();
            } else if (sub == 2) {
                for (size_t i = 0; i < keranjang.size(); ++i) {
                    int idxGudang = cariBarang(keranjang[i].kode);
                    if (idxGudang != -1) gudang[idxGudang].stok += keranjang[i].qty;
                }
                keranjang.clear();
                kotakPesan("DIKOSONGKAN", "Seluruh isi keranjang telah dikosongkan.", C_YELLOW);
                tungguEnter();
            }
        }
        else if (aksi == 3) {
            // Cari & Urutkan Produk untuk Pembeli
            bersihkanLayar();
            renderHeader("CARI & URUTKAN PRODUK", C_BG_GREEN);
            judulFormKotak("PENCARIAN KATALOG PELANGGAN", "Cari produk favorit atau urutkan harga paling terjangkau");
            warna(C_WHITE);
            cout << "     [1] Cari Nama / Kategori Produk\n";
            cout << "     [2] Urutkan Harga Termurah -> Termahal\n";
            cout << "     [3] Urutkan Harga Termahal -> Termurah\n";
            cout << "     [4] Tampilkan Hanya Produk yang Ready Stock\n\n";
            warna(C_RESET);

            int m = (int)bacaAngka("Pilih Mode [1 - 4]", 1, 4);
            vector<Barang> hasil;
            if (m == 1) {
                string kw = hurufKecil(bacaTeks("Kata Kunci Produk"));
                for (size_t i = 0; i < gudang.size(); ++i) {
                    if (hurufKecil(gudang[i].nama).find(kw) != string::npos ||
                        hurufKecil(gudang[i].kategori).find(kw) != string::npos ||
                        hurufKecil(gudang[i].kode).find(kw) != string::npos) {
                        hasil.push_back(gudang[i]);
                    }
                }
                renderEtalasePembeli(hasil, "HASIL PENCARIAN: '" + kw + "'");
            } else if (m == 2) {
                hasil = gudang;
                sort(hasil.begin(), hasil.end(), urutMurahDulu);
                renderEtalasePembeli(hasil, "KATALOG HARGA TERMURAH -> TERMAHAL");
            } else if (m == 3) {
                hasil = gudang;
                sort(hasil.begin(), hasil.end(), urutMahalDulu);
                renderEtalasePembeli(hasil, "KATALOG HARGA TERMAHAL -> TERMURAH");
            } else {
                for (size_t i = 0; i < gudang.size(); ++i) {
                    if (gudang[i].stok > 0) hasil.push_back(gudang[i]);
                }
                renderEtalasePembeli(hasil, "DAFTAR PRODUK READY STOCK");
            }
            tungguEnter();
        }
        else if (aksi == 4) {
            // Klaim Voucher Promo Pembeli
            bersihkanLayar();
            renderHeader("VOUCHER DISKON PELANGGAN", C_BG_PURPLE);
            judulFormKotak(
                "DAFTAR VOUCHER RESMI MAUL STORE",
                "1) MAUL10 : Diskon 10% semua produk  |  2) HEMAT50 : Potongan Rp 50.000 (Min. Rp 500.000)"
            );
            string kodeV = hurufBesar(bacaTeks("Masukkan Kode Voucher (0 hapus)", true));
            if (kodeV == "0" || kodeV.empty()) {
                voucherAktif = "";
                kotakPesan("INFO", "Kode voucher dilepas.", C_YELLOW);
            } else if (kodeV == "MAUL10" || kodeV == "HEMAT50") {
                voucherAktif = kodeV;
                kotakPesan("VOUCHER AKTIF", "Kode '" + voucherAktif + "' berhasil dipasang ke keranjang Anda!", C_GREEN);
            } else {
                kotakPesan("TIDAK VALID", "Kode voucher tidak dikenali. Gunakan MAUL10 atau HEMAT50.", C_RED);
            }
            tungguEnter();
        }
        else if (aksi == 5) {
            // Checkout Pembayaran Pembeli
            if (keranjang.empty()) {
                kotakPesan("KERANJANG KOSONG", "Silakan pilih produk terlebih dahulu melalui menu [1].", C_RED);
                tungguEnter();
                continue;
            }

            bersihkanLayar();
            renderHeader("CHECKOUT PEMBAYARAN PEMBELI", C_BG_GREEN);
            tampilkanKotakKeranjangPembeli(keranjang, voucherAktif);

            long long subtotal = 0;
            int totQty = 0;
            for (size_t i = 0; i < keranjang.size(); ++i) {
                subtotal += keranjang[i].subtotal;
                totQty   += keranjang[i].qty;
            }
            long long diskon = hitungDiskonPembeli(subtotal, voucherAktif);
            long long grandTotal = subtotal - diskon;

            cout << "\n";
            warna(C_YELLOW);
            cout << "   Pilih Metode Pembayaran:\n";
            warna(C_WHITE);
            cout << "     [1] Uang Tunai (Cash)\n";
            cout << "     [2] QRIS / E-Wallet (GoPay, OVO, DANA, ShopeePay)\n";
            cout << "     [3] Transfer Bank / Kartu Debit\n\n";
            warna(C_RESET);

            int mBayar = (int)bacaAngka("Metode Pembayaran [1 - 3]", 1, 3);
            string namaMetode = (mBayar == 1) ? "TUNAI" : ((mBayar == 2) ? "QRIS" : "TRANSFER");

            long long uangBayar = grandTotal;
            if (mBayar == 1) {
                uangBayar = bacaAngka("Masukkan Uang Tunai Anda (Min " + formatRupiah(grandTotal) + ")", grandTotal, 9999999999LL);
            } else {
                kotakPesan("PEMBAYARAN " + namaMetode, "Tagihan pas sebesar " + formatRupiah(grandTotal) + " berhasil diverifikasi otomatis!", C_CYAN);
            }

            Transaksi trx;
            trx.noNota      = notaOtomatisBaru();
            trx.waktu       = ambilWaktu();
            trx.namaPembeli = namaPembeli;
            trx.metodeBayar = namaMetode;
            trx.jmlJenis    = (int)keranjang.size();
            trx.totalQty    = totQty;
            trx.subtotal    = subtotal;
            trx.diskon      = diskon;
            trx.grandTotal  = grandTotal;
            riwayat.push_back(trx);

            simpanDatabase();
            bersihkanLayar();
            renderHeader("STRUK RESMI PEMBELIAN PELANGGAN", C_BG_GREEN);
            cetakStrukModern(trx, keranjang, uangBayar, voucherAktif);

            keranjang.clear();
            voucherAktif = "";
            tungguEnter();
        }
        else if (aksi == 6) {
            bersihkanLayar();
            renderHeader("RIWAYAT BELANJA SAYA", C_BG_GREEN);
            vector<Transaksi> milikSaya;
            for (size_t i = 0; i < riwayat.size(); ++i) {
                if (hurufKecil(riwayat[i].namaPembeli) == hurufKecil(namaPembeli)) {
                    milikSaya.push_back(riwayat[i]);
                }
            }
            tampilkanTabelRiwayat(milikSaya, "DAFTAR TRANSAKSI ATAS NAMA: " + namaPembeli);
            tungguEnter();
        }
        else if (aksi == 7) {
            string baru = bacaTeks("Masukkan Nama Pembeli Baru");
            namaPembeli = baru;
            kotakPesan("BERHASIL", "Nama aktif diganti menjadi: " + namaPembeli, C_GREEN);
            tungguEnter();
        }
    }
}

// ============================================================================
// ============================  PORTAL 2: ADMIN  =============================
// ============================================================================
void renderKartuAdmin() {
    int jmlJenis = (int)gudang.size();
    long long totalStok = 0;
    long long nilaiModal = 0;
    long long nilaiJual = 0;
    int jmlTipis = 0;
    int jmlHabis = 0;

    for (size_t i = 0; i < gudang.size(); ++i) {
        totalStok  += gudang[i].stok;
        nilaiModal += (long long)gudang[i].stok * gudang[i].hargaModal;
        nilaiJual  += (long long)gudang[i].stok * gudang[i].hargaJual;
        if (gudang[i].stok == 0) jmlHabis++;
        else if (gudang[i].stok <= gudang[i].stokMin) jmlTipis++;
    }

    long long omzetKasir = 0;
    for (size_t i = 0; i < riwayat.size(); ++i) omzetKasir += riwayat[i].grandTotal;

    string atap  = string(1, B_TL) + ulangChar(B_H, 24) + string(1, B_TR);
    string dasar = string(1, B_BL) + ulangChar(B_H, 24) + string(1, B_BR);

    warna(C_MUTED);
    cout << "  " << atap << "  " << atap << "  " << atap << "  " << atap << "\n";

    cout << "  " << B_V << " "; warna(C_CYAN);    cout << SYM_DOT << " " << rataKiri("JUMLAH & TOTAL STOK", 20);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";
    warna(C_YELLOW);  cout << SYM_DOT << " " << rataKiri("KONDISI STOK GUDANG", 20);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";
    warna(C_GREEN);   cout << SYM_DOT << " " << rataKiri("TOTAL NILAI BARANG", 20);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";
    warna(C_MAGENTA); cout << SYM_DOT << " " << rataKiri("OMZET & POTENSI LABA", 20);
    warna(C_MUTED); cout << " " << B_V << "\n";

    cout << "  " << B_V << " ";
    warna(C_WHITE);
    cout << rataKiri(keString(jmlJenis) + " Jenis / " + formatAngkaTitik(totalStok) + " Unit", 22);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";

    if (jmlHabis > 0) warna(C_RED);
    else if (jmlTipis > 0) warna(C_YELLOW);
    else warna(C_GREEN);
    cout << rataKiri("Tipis: " + keString(jmlTipis) + "  |  Habis: " + keString(jmlHabis), 22);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";

    warna(C_GREEN);
    cout << rataKiri(formatRupiah(nilaiJual), 22);
    warna(C_MUTED); cout << " " << B_V << "  " << B_V << " ";

    warna(C_WHITE);
    cout << rataKiri(formatRupiah(omzetKasir), 22);
    warna(C_MUTED); cout << " " << B_V << "\n";

    int stokAman = jmlJenis - jmlTipis - jmlHabis;
    cout << "  " << B_V << " "; warna(C_MUTED); cout << rataKiri("Transaksi : " + keString((long long)riwayat.size()) + " Nota", 22);
    cout << " " << B_V << "  " << B_V << " ";   cout << rataKiri("Stok Aman : " + keString(stokAman) + " Barang", 22);
    cout << " " << B_V << "  " << B_V << " ";   cout << rataKiri("Modal: " + formatRupiah(nilaiModal), 22);
    cout << " " << B_V << "  " << B_V << " ";
    warna(C_CYAN);
    cout << rataKiri("Laba : +" + formatRupiah(nilaiJual - nilaiModal), 22);
    warna(C_MUTED); cout << " " << B_V << "\n";

    cout << "  " << dasar << "  " << dasar << "  " << dasar << "  " << dasar << "\n";
    warna(C_RESET);
}

void garisTabelAdmin(char kiri, char tengah, char kanan) {
    const int w[9] = {4, 9, 25, 12, 6, 6, 14, 15, 9};
    warna(C_MUTED);
    cout << "  " << kiri;
    for (int i = 0; i < 9; ++i) cout << ulangChar(B_H, w[i]) << (i < 8 ? tengah : kanan);
    cout << "\n";
    warna(C_RESET);
}

void renderTabelAdmin(const vector<Barang>& data, const string& judul) {
    cout << "\n  ";
    warna(C_YELLOW);
    cout << SYM_ARROW << " " << judul << " ";
    warna(C_MUTED);
    cout << "(" << data.size() << " jenis barang)\n";

    garisTabelAdmin(B_TL, B_TT, B_TR);

    warna(C_MUTED); cout << "  " << B_V;
    warna(C_BG_NAVY);
    cout << " " << rataTengah("No", 2) << " " << B_V
         << " " << rataKiri("Kode", 7) << " " << B_V
         << " " << rataKiri("Nama Barang", 23) << " " << B_V
         << " " << rataKiri("Kategori", 10) << " " << B_V
         << " " << rataTengah("Sat", 4) << " " << B_V
         << " " << rataKanan("Stok", 4) << " " << B_V
         << " " << rataKanan("Harga Satuan", 12) << " " << B_V
         << " " << rataKanan("Jumlah Nilai", 13) << " " << B_V
         << " " << rataTengah("Status", 7) << " ";
    warna(C_MUTED); cout << B_V << "\n";

    garisTabelAdmin(B_LT, B_CR, B_RT);

    if (data.empty()) {
        warna(C_MUTED); cout << "  " << B_V;
        warna(C_RED);   cout << rataTengah("Tidak ada data barang yang sesuai untuk ditampilkan.", 108);
        warna(C_MUTED); cout << B_V << "\n";
        garisTabelAdmin(B_BL, B_BT, B_BR);
        return;
    }

    long long sumStok = 0;
    long long sumNilai = 0;

    for (size_t i = 0; i < data.size(); ++i) {
        const Barang& b = data[i];
        long long jumlahNilai = (long long)b.stok * b.hargaJual;
        sumStok  += b.stok;
        sumNilai += jumlahNilai;

        string labelStatus = string(1, SYM_DOT) + " AMAN ";
        int warnaStok = C_GREEN;
        if (b.stok == 0) {
            labelStatus = string(1, SYM_DOT) + " HABIS";
            warnaStok = C_RED;
        } else if (b.stok <= b.stokMin) {
            labelStatus = string(1, SYM_DOT) + " TIPIS";
            warnaStok = C_YELLOW;
        }

        warna(C_MUTED);  cout << "  " << B_V << " ";
        warna(C_MUTED);  cout << rataKanan(keString((long long)(i + 1)), 2);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(C_CYAN);   cout << rataKiri(b.kode, 7);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(C_WHITE);  cout << rataKiri(b.nama, 23);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(C_MUTED);  cout << rataKiri(b.kategori, 10);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(C_MUTED);  cout << rataTengah(b.satuan, 4);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(warnaStok);cout << rataKanan(keString(b.stok), 4);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(C_WHITE);  cout << formatSelRupiah(b.hargaJual, 12);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(C_GREEN);  cout << formatSelRupiah(jumlahNilai, 13);
        warna(C_MUTED);  cout << " " << B_V << " ";
        warna(warnaStok);cout << rataKiri(labelStatus, 7);
        warna(C_MUTED);  cout << " " << B_V << "\n";
    }

    warna(C_MUTED);
    cout << "  " << B_LT
         << ulangChar(B_H, 4) << B_BT << ulangChar(B_H, 9) << B_BT
         << ulangChar(B_H, 25) << B_BT << ulangChar(B_H, 12) << B_BT
         << ulangChar(B_H, 6) << B_CR << ulangChar(B_H, 6) << B_CR
         << ulangChar(B_H, 14) << B_CR << ulangChar(B_H, 15) << B_CR
         << ulangChar(B_H, 9) << B_RT << "\n";

    cout << "  " << B_V << " ";
    warna(C_YELLOW);
    cout << rataKiri("TOTAL REKAPITULASI (" + keString((long long)data.size()) + " Jenis Barang Terdaftar)", 58);
    warna(C_MUTED); cout << " " << B_V << " ";
    warna(C_WHITE); cout << rataKanan(keString(sumStok), 4);
    warna(C_MUTED); cout << " " << B_V << " ";
    warna(C_CYAN);  cout << rataKanan("TOTAL NILAI:", 12);
    warna(C_MUTED); cout << " " << B_V << " ";
    warna(C_GREEN); cout << formatSelRupiah(sumNilai, 13);
    warna(C_MUTED); cout << " " << B_V << " ";
    warna(C_CYAN);  cout << rataTengah("AKTIF", 7);
    warna(C_MUTED); cout << " " << B_V << "\n";

    cout << "  " << B_BL
         << ulangChar(B_H, 60) << B_BT << ulangChar(B_H, 6)  << B_BT
         << ulangChar(B_H, 14) << B_BT << ulangChar(B_H, 15) << B_BT
         << ulangChar(B_H, 9)  << B_BR << "\n";
    warna(C_RESET);
}

void renderPanelMenuAdmin() {
    string atap  = string(1, B_TL) + ulangChar(B_H, 52) + string(1, B_TR);
    string sekat = string(1, B_LT) + ulangChar(B_H, 52) + string(1, B_RT);
    string dasar = string(1, B_BL) + ulangChar(B_H, 52) + string(1, B_BR);

    cout << "\n";
    warna(C_MUTED);
    cout << "  " << atap << "  " << atap << "\n";

    cout << "  " << B_V << " ";
    warna(C_CYAN);   cout << SYM_DOT << " " << rataKiri("KELOLA INVENTARIS & STOK GUDANG", 48);
    warna(C_MUTED);  cout << " " << B_V << "  " << B_V << " ";
    warna(C_YELLOW); cout << SYM_DOT << " " << rataKiri("KASIR ADMIN, LAPORAN & GANTI PERAN", 48);
    warna(C_MUTED);  cout << " " << B_V << "\n";

    cout << "  " << sekat << "  " << sekat << "\n";

    const char* kodeKiri[5]  = {"[1]", "[2]", "[3]", "[4]", "[5]"};
    const char* teksKiri[5]  = {
        "Detail Inventaris & Grafik Bar Stok",
        "Tambah Barang Baru ke Gudang",
        "Update Stok Barang (Masuk / Keluar)",
        "Ubah Nama, Kategori & Harga Barang",
        "Hapus Barang dari Database"
    };

    const char* kodeKanan[5] = {"[6]", "[7]", "[8]", "[9]", "[0]"};
    const char* teksKanan[5] = {
        "Cari Barang & Filter Stok Menipis",
        "Urutkan Barang (Harga / Stok / Nama)",
        "Kasir POS Admin & Cetak Struk",
        "Laporan Semua Pesanan Pembeli & Omzet",
        "Keluar Admin (Kembali Pilih Peran)"
    };

    for (int i = 0; i < 5; ++i) {
        warna(C_MUTED); cout << "  " << B_V << "  ";
        warna(C_CYAN);  cout << kodeKiri[i] << " ";
        warna(C_WHITE); cout << rataKiri(teksKiri[i], 45);
        warna(C_MUTED); cout << " " << B_V << "  " << B_V << "  ";

        if (i == 2) warna(C_GREEN);
        else if (i == 4) warna(C_RED);
        else warna(C_YELLOW);
        cout << kodeKanan[i] << " ";

        if (i == 2) warna(C_GREEN);
        else if (i == 4) warna(C_MUTED);
        else warna(C_WHITE);
        cout << rataKiri(teksKanan[i], 45);
        warna(C_MUTED); cout << " " << B_V << "\n";
    }

    cout << "  " << dasar << "  " << dasar << "\n";
    warna(C_RESET);
}

void adminDetailAnalisis() {
    bersihkanLayar();
    renderHeader("ADMIN - GRAFIK VISUALISASI STOK");
    renderKartuAdmin();
    renderTabelAdmin(gudang, "TABEL LENGKAP INVENTARIS BARANG");

    if (!gudang.empty()) {
        cout << "\n  ";
        warna(C_YELLOW);
        cout << SYM_ARROW << " GRAFIK VISUAL KETERSEDIAAN STOK PER BARANG\n";
        warna(C_MUTED);
        cout << "  " << B_TL << ulangChar(B_H, 108) << B_TR << "\n";

        int maksStok = 1;
        for (size_t i = 0; i < gudang.size(); ++i) {
            if (gudang[i].stok > maksStok) maksStok = gudang[i].stok;
        }

        for (size_t i = 0; i < gudang.size(); ++i) {
            const Barang& b = gudang[i];
            int lebarBar = 44;
            int isi = (b.stok * lebarBar) / maksStok;
            if (b.stok > 0 && isi == 0) isi = 1;
            int kosong = lebarBar - isi;

            int wBar = C_GREEN;
            if (b.stok == 0) wBar = C_RED;
            else if (b.stok <= b.stokMin) wBar = C_YELLOW;

            warna(C_MUTED); cout << "  " << B_V << "  ";
            warna(C_CYAN);  cout << rataKiri(b.kode, 8) << " ";
            warna(C_WHITE); cout << rataKiri(b.nama, 26) << " ";
            warna(wBar);    cout << ulangChar(SYM_BLOCK, isi);
            warna(C_MUTED); cout << ulangChar(SYM_SHADE, kosong) << "  ";
            warna(wBar);    cout << rataKanan(keString(b.stok) + " " + b.satuan, 10);
            warna(C_MUTED); cout << "  (Min: " << setw(2) << b.stokMin << ")   " << B_V << "\n";
        }
        warna(C_MUTED);
        cout << "  " << B_BL << ulangChar(B_H, 108) << B_BR << "\n";
        warna(C_RESET);
    }
    tungguEnter();
}

void adminTambahBarang() {
    bersihkanLayar();
    renderHeader("ADMIN - TAMBAH BARANG BARU");
    string saranKode = kodeOtomatisBaru();

    judulFormKotak(
        "FORMULIR PENAMBAHAN BARANG GUDANG",
        "Kode otomatis siap pakai: " + saranKode + " (Tekan ENTER pada Kode untuk pakai otomatis)"
    );

    string kode = bacaTeks("Kode Barang [" + saranKode + "]", true);
    if (kode.empty()) {
        kode = saranKode;
    } else if (cariBarang(kode) != -1) {
        kotakPesan("GAGAL", "Kode barang '" + kode + "' sudah terdaftar!", C_RED);
        tungguEnter();
        return;
    }

    string nama     = bacaTeks("Nama Barang");
    string kategori = bacaTeks("Kategori Barang");
    string satuan   = bacaTeks("Satuan (Pcs/Unit/Box)");
    int stokAwal    = (int)bacaAngka("Stok Awal", 0, 9999);
    int stokMin     = (int)bacaAngka("Batas Stok Minimum", 1, 9999);
    long long modal = bacaAngka("Harga Modal Satuan (Rp)", 0, 999999999LL);
    long long jual  = bacaAngka("Harga Jual Satuan (Rp)", modal, 999999999LL);

    gudang.push_back(buatBarang(kode, nama, kategori, satuan, stokAwal, stokMin, modal, jual));
    simpanDatabase();

    kotakPesan("BERHASIL", nama + " (" + kode + ") ditambahkan & langsung tampil di Etalase Pembeli!", C_GREEN);
    tungguEnter();
}

void adminUpdateStok() {
    bersihkanLayar();
    renderHeader("ADMIN - MUTASI STOK BARANG");
    renderTabelAdmin(gudang, "PILIH BARANG UNTUK UPDATE STOK");
    if (gudang.empty()) { tungguEnter(); return; }

    judulFormKotak("MUTASI STOK GUDANG (MASUK / KELUAR)", "Ketik Nomor Urut atau Kode Barang (ketik 0 untuk kembali)");
    string pilih = bacaTeks("Nomor / Kode Barang");
    if (pilih == "0") return;

    int idx = cariBarang(pilih);
    if (idx == -1) {
        kotakPesan("TIDAK DITEMUKAN", "Barang tidak terdaftar.", C_RED);
        tungguEnter();
        return;
    }

    Barang& b = gudang[idx];
    cout << "\n   ";
    warna(C_BG_NAVY);
    cout << " DIPILIH: " << b.kode << " - " << b.nama << " (Stok Saat Ini: " << b.stok << " " << b.satuan << ") ";
    warna(C_RESET);
    cout << "\n\n";
    warna(C_GREEN);  cout << "     [1] Barang Masuk  (+ Restock Gudang)\n";
    warna(C_YELLOW); cout << "     [2] Barang Keluar (- Kurangi Stok)\n\n";
    warna(C_RESET);

    int jenis = (int)bacaAngka("Pilih Jenis Mutasi [1 / 2]", 1, 2);
    if (jenis == 1) {
        int jml = (int)bacaAngka("Jumlah Barang Masuk (+)", 1, 9999 - b.stok);
        b.stok += jml;
        simpanDatabase();
        kotakPesan("STOK BERTAMBAH", b.nama + " bertambah +" + keString(jml) + " -> Stok baru: " + keString(b.stok) + " " + b.satuan, C_GREEN);
    } else {
        if (b.stok <= 0) {
            kotakPesan("STOK KOSONG", "Stok barang ini sudah 0.", C_RED);
            tungguEnter();
            return;
        }
        int jml = (int)bacaAngka("Jumlah Barang Keluar (-)", 1, b.stok);
        b.stok -= jml;
        simpanDatabase();
        kotakPesan("STOK BERKURANG", b.nama + " dikurangi -" + keString(jml) + " -> Sisa stok: " + keString(b.stok) + " " + b.satuan, C_YELLOW);
    }
    tungguEnter();
}

void adminEditBarang() {
    bersihkanLayar();
    renderHeader("ADMIN - UBAH DATA & HARGA");
    renderTabelAdmin(gudang, "PILIH BARANG YANG AKAN DIUBAH");
    if (gudang.empty()) { tungguEnter(); return; }

    cout << "\n";
    string pilih = bacaTeks("Nomor / Kode Barang (0 batal)");
    if (pilih == "0") return;

    int idx = cariBarang(pilih);
    if (idx == -1) {
        kotakPesan("TIDAK DITEMUKAN", "Nomor atau kode barang tidak valid.", C_RED);
        tungguEnter();
        return;
    }

    Barang& b = gudang[idx];
    judulFormKotak("EDIT: " + b.nama + " (" + b.kode + ")", "Tekan ENTER langsung apabila kolom tidak ingin diubah");

    string namaBaru = bacaTeks("Nama [" + potong(b.nama, 16) + "]", true);
    if (!namaBaru.empty()) b.nama = namaBaru;

    string katBaru = bacaTeks("Kategori [" + b.kategori + "]", true);
    if (!katBaru.empty()) b.kategori = katBaru;

    string satBaru = bacaTeks("Satuan [" + b.satuan + "]", true);
    if (!satBaru.empty()) b.satuan = satBaru;

    string hModalBaru = bacaTeks("Modal [" + formatAngkaTitik(b.hargaModal) + "]", true);
    if (!hModalBaru.empty()) {
        istringstream iss(hModalBaru);
        long long v = -1;
        if ((iss >> v) && v >= 0) b.hargaModal = v;
    }

    string hJualBaru = bacaTeks("Harga Jual [" + formatAngkaTitik(b.hargaJual) + "]", true);
    if (!hJualBaru.empty()) {
        istringstream iss(hJualBaru);
        long long v = -1;
        if ((iss >> v) && v >= 0) b.hargaJual = v;
    }

    simpanDatabase();
    kotakPesan("TERSIMPAN", "Perubahan '" + b.nama + "' berhasil diperbarui!", C_GREEN);
    tungguEnter();
}

void adminHapusBarang() {
    bersihkanLayar();
    renderHeader("ADMIN - HAPUS DATA BARANG");
    renderTabelAdmin(gudang, "PILIH BARANG YANG INGIN DIHAPUS");
    if (gudang.empty()) { tungguEnter(); return; }

    cout << "\n";
    string pilih = bacaTeks("Nomor / Kode Barang (0 batal)");
    if (pilih == "0") return;

    int idx = cariBarang(pilih);
    if (idx == -1) {
        kotakPesan("TIDAK DITEMUKAN", "Barang tidak ditemukan.", C_RED);
        tungguEnter();
        return;
    }

    string targetNama = gudang[idx].nama;
    string yakin = bacaTeks("Ketik 'Y' untuk hapus '" + potong(targetNama, 15) + "'");
    if (yakin == "Y" || yakin == "y") {
        gudang.erase(gudang.begin() + idx);
        simpanDatabase();
        kotakPesan("TERHAPUS", "Barang '" + targetNama + "' telah dihapus dari gudang.", C_GREEN);
    } else {
        kotakPesan("DIBATALKAN", "Data barang batal dihapus.", C_YELLOW);
    }
    tungguEnter();
}

void adminCariFilter() {
    bersihkanLayar();
    renderHeader("ADMIN - PENCARIAN & FILTER");
    judulFormKotak("FILTER CEPAT INVENTARIS GUDANG", "Temukan barang berdasarkan kata kunci, stok kritis, atau rentang harga");

    warna(C_WHITE);
    cout << "     [1] Cari Kata Kunci (Nama / Kode / Kategori)\n";
    cout << "     [2] Filter Khusus Barang Stok Menipis & Habis\n";
    cout << "     [3] Filter Berdasarkan Rentang Harga Jual\n\n";
    warna(C_RESET);

    int mode = (int)bacaAngka("Pilih Mode [1 - 3]", 1, 3);
    vector<Barang> hasil;

    if (mode == 1) {
        string kw = hurufKecil(bacaTeks("Kata Kunci Pencarian"));
        for (size_t i = 0; i < gudang.size(); ++i) {
            if (hurufKecil(gudang[i].nama).find(kw) != string::npos ||
                hurufKecil(gudang[i].kode).find(kw) != string::npos ||
                hurufKecil(gudang[i].kategori).find(kw) != string::npos) {
                hasil.push_back(gudang[i]);
            }
        }
        renderTabelAdmin(hasil, "HASIL PENCARIAN: '" + kw + "'");
    } else if (mode == 2) {
        for (size_t i = 0; i < gudang.size(); ++i) {
            if (gudang[i].stok <= gudang[i].stokMin) hasil.push_back(gudang[i]);
        }
        renderTabelAdmin(hasil, "BARANG STOK MENIPIS / HABIS (PRIORITAS RESTOCK)");
    } else {
        long long minH = bacaAngka("Harga Minimum (Rp)", 0, 999999999LL);
        long long maxH = bacaAngka("Harga Maksimum (Rp)", minH, 999999999LL);
        for (size_t i = 0; i < gudang.size(); ++i) {
            if (gudang[i].hargaJual >= minH && gudang[i].hargaJual <= maxH) hasil.push_back(gudang[i]);
        }
        renderTabelAdmin(hasil, "RENTANG HARGA " + formatRupiah(minH) + " s/d " + formatRupiah(maxH));
    }
    tungguEnter();
}

bool urutNamaAsc(const Barang& a, const Barang& b)  { return hurufKecil(a.nama) < hurufKecil(b.nama); }
bool urutStokAsc(const Barang& a, const Barang& b)  { return a.stok < b.stok; }
bool urutStokDesc(const Barang& a, const Barang& b) { return a.stok > b.stok; }

void adminSorting() {
    bersihkanLayar();
    renderHeader("ADMIN - PENGURUTAN BARANG");
    judulFormKotak("URUTKAN TAMPILAN TABEL INVENTARIS", "Pilih kriteria pengurutan tabel inventaris");

    warna(C_WHITE);
    cout << "     [1] Nama Barang Abjad (A -> Z)\n";
    cout << "     [2] Harga Satuan Termahal -> Termurah\n";
    cout << "     [3] Harga Satuan Termurah -> Termahal\n";
    cout << "     [4] Jumlah Stok Terendah -> Tertinggi\n";
    cout << "     [5] Jumlah Stok Tertinggi -> Terendah\n\n";
    warna(C_RESET);

    int p = (int)bacaAngka("Pilih Urutan [1 - 5]", 1, 5);
    vector<Barang> urut = gudang;
    if (p == 1) sort(urut.begin(), urut.end(), urutNamaAsc);
    else if (p == 2) sort(urut.begin(), urut.end(), urutMahalDulu);
    else if (p == 3) sort(urut.begin(), urut.end(), urutMurahDulu);
    else if (p == 4) sort(urut.begin(), urut.end(), urutStokAsc);
    else sort(urut.begin(), urut.end(), urutStokDesc);

    renderTabelAdmin(urut, "DAFTAR BARANG SETELAH DIURUTKAN");
    tungguEnter();
}

void adminKasirPos() {
    vector<ItemKeranjang> keranjang;
    string namaPelanggan = "";

    bersihkanLayar();
    renderHeader("ADMIN - KASIR POS TOKO");
    judulFormKotak("KASIR CEPAT ADMIN (WALK-IN CUSTOMER)", "Masukkan nama pembeli di meja kasir (ENTER untuk 'Walk-In Kasir')");
    namaPelanggan = bacaTeks("Nama Pembeli [Walk-In Kasir]", true);
    if (namaPelanggan.empty()) namaPelanggan = "Walk-In Kasir";

    while (true) {
        bersihkanLayar();
        renderHeader("ADMIN - KASIR POS (" + namaPelanggan + ")");
        renderTabelAdmin(gudang, "KATALOG BARANG GUDANG");
        if (!keranjang.empty()) tampilkanKotakKeranjangPembeli(keranjang, "");

        cout << "\n   ";
        warna(C_MUTED);
        cout << "Ketik Nomor/Kode Barang untuk tambah | Ketik [S] Bayar & Cetak Struk | [0] Batal\n\n";
        warna(C_RESET);

        string pilih = bacaTeks("Pilih Barang / [S] / [0]");
        if (pilih == "0") {
            for (size_t i = 0; i < keranjang.size(); ++i) {
                int idx = cariBarang(keranjang[i].kode);
                if (idx != -1) gudang[idx].stok += keranjang[i].qty;
            }
            return;
        }
        if (pilih == "S" || pilih == "s") {
            if (keranjang.empty()) {
                kotakPesan("KOSONG", "Masukkan minimal 1 barang terlebih dahulu.", C_RED);
                tungguEnter();
                continue;
            }
            break;
        }

        int idx = cariBarang(pilih);
        if (idx == -1) {
            kotakPesan("TIDAK DITEMUKAN", "Nomor atau kode barang tidak valid.", C_RED);
            tungguEnter();
            continue;
        }
        Barang& b = gudang[idx];
        if (b.stok <= 0) {
            kotakPesan("HABIS", "Stok '" + b.nama + "' sedang 0.", C_RED);
            tungguEnter();
            continue;
        }

        int qty = (int)bacaAngka("Jumlah Beli (Maks " + keString(b.stok) + ")", 1, b.stok);
        b.stok -= qty;

        bool ada = false;
        for (size_t i = 0; i < keranjang.size(); ++i) {
            if (keranjang[i].kode == b.kode) {
                keranjang[i].qty += qty;
                keranjang[i].subtotal = (long long)keranjang[i].qty * keranjang[i].harga;
                ada = true;
                break;
            }
        }
        if (!ada) {
            ItemKeranjang ik;
            ik.kode = b.kode; ik.nama = b.nama; ik.satuan = b.satuan;
            ik.qty = qty; ik.harga = b.hargaJual;
            ik.subtotal = (long long)qty * b.hargaJual;
            keranjang.push_back(ik);
        }
    }

    long long subtotal = 0;
    int totalUnit = 0;
    for (size_t i = 0; i < keranjang.size(); ++i) {
        subtotal += keranjang[i].subtotal;
        totalUnit += keranjang[i].qty;
    }
    long long diskon = (subtotal >= 1000000LL) ? (subtotal * 5 / 100) : 0;
    long long grandTotal = subtotal - diskon;

    long long bayar = bacaAngka("Uang Tunai Diterima (Min " + formatRupiah(grandTotal) + ")", grandTotal, 9999999999LL);

    Transaksi trx;
    trx.noNota      = notaOtomatisBaru();
    trx.waktu       = ambilWaktu();
    trx.namaPembeli = namaPelanggan;
    trx.metodeBayar = "TUNAI";
    trx.jmlJenis    = (int)keranjang.size();
    trx.totalQty    = totalUnit;
    trx.subtotal    = subtotal;
    trx.diskon      = diskon;
    trx.grandTotal  = grandTotal;
    riwayat.push_back(trx);

    simpanDatabase();
    bersihkanLayar();
    renderHeader("STRUK TRANSAKSI KASIR ADMIN");
    cetakStrukModern(trx, keranjang, bayar, "");
    tungguEnter();
}

void jalankanPortalAdmin() {
    bersihkanLayar();
    renderHeader("VERIFIKASI AKSES ADMIN GUDANG");
    judulFormKotak(
        "LOGIN PENGELOLA / ADMIN TOKO",
        "PIN Admin Default: " + PIN_ADMIN_DEFAULT + "  (Ketik 0 untuk kembali ke Menu Pilih Peran)"
    );

    string pin = bacaTeks("Masukkan PIN / Password Admin");
    if (pin == "0") return;
    if (pin != PIN_ADMIN_DEFAULT) {
        kotakPesan("AKSES DITOLAK", "PIN Admin salah! Gunakan '" + PIN_ADMIN_DEFAULT + "' untuk masuk ke Dashboard Admin.", C_RED);
        tungguEnter();
        return;
    }

    while (true) {
        bersihkanLayar();
        renderHeader("DASHBOARD ADMIN GUDANG");
        renderKartuAdmin();
        renderTabelAdmin(gudang, "DAFTAR STOK, HARGA & JUMLAH NILAI BARANG");
        renderPanelMenuAdmin();

        cout << "\n";
        int menu = (int)bacaAngka("Pilih Menu Admin [0 - 9]", 0, 9);

        switch (menu) {
            case 1: adminDetailAnalisis(); break;
            case 2: adminTambahBarang();   break;
            case 3: adminUpdateStok();     break;
            case 4: adminEditBarang();     break;
            case 5: adminHapusBarang();    break;
            case 6: adminCariFilter();     break;
            case 7: adminSorting();        break;
            case 8: adminKasirPos();       break;
            case 9:
                bersihkanLayar();
                renderHeader("LAPORAN PENJUALAN & PESANAN PEMBELI");
                renderKartuAdmin();
                tampilkanTabelRiwayat(riwayat, "SELURUH RIWAYAT TRANSAKSI PEMBELI & KASIR");
                tungguEnter();
                break;
            case 0:
                simpanDatabase();
                return;
        }
    }
}

// ============================================================================
// GERBANG UTAMA: MENU PILIH PERAN (PEMBELI vs ADMIN) - LEBAR 110 SIMETRIS
// ============================================================================
void renderGerbangUtama() {
    bersihkanLayar();
    renderHeader("PILIH MODE AKSES PENGGUNA");

    int jmlReady = 0;
    long long totalUnit = 0;
    for (size_t i = 0; i < gudang.size(); ++i) {
        if (gudang[i].stok > 0) jmlReady++;
        totalUnit += gudang[i].stok;
    }

    string atap  = string(1, B_TL) + ulangChar(B_H, 52) + string(1, B_TR);
    string sekat = string(1, B_LT) + ulangChar(B_H, 52) + string(1, B_RT);
    string dasar = string(1, B_BL) + ulangChar(B_H, 52) + string(1, B_BR);

    cout << "\n";
    warna(C_MUTED);
    cout << "  " << atap << "  " << atap << "\n";

    // Judul 2 Kartu Peran
    cout << "  " << B_V;
    warna(C_BG_GREEN);
    cout << rataTengah("[1] MASUK SEBAGAI PEMBELI (PELANGGAN)", 52);
    warna(C_MUTED);
    cout << B_V << "  " << B_V;
    warna(C_BG_NAVY);
    cout << rataTengah("[2] MASUK SEBAGAI ADMIN / PENGELOLA TOKO", 52);
    warna(C_MUTED);
    cout << B_V << "\n";

    cout << "  " << sekat << "  " << sekat << "\n";

    const string infoPembeli[6] = {
        "Lihat katalog produk & stok secara real-time",
        "Tambah banyak barang sekaligus ke keranjang",
        "Cari produk cepat & urutkan harga termurah",
        "Pakai kode voucher promo (MAUL10 / HEMAT50)",
        "Bayar Tunai, QRIS, atau Transfer + Cetak Struk",
        "Ready : " + keString(jmlReady) + " Produk (" + keString(totalUnit) + " Unit Tersedia)"
    };

    const string infoAdmin[6] = {
        "Dashboard KPI: Jumlah Stok, Nilai Aset & Laba",
        "Tambah produk baru, ubah modal & harga jual",
        "Kelola mutasi stok masuk (+) & stok keluar (-)",
        "Grafik batang visual stok & alert stok tipis",
        "Pantau semua pesanan Pembeli & laporan omzet",
        "PIN Akses Admin : " + PIN_ADMIN_DEFAULT
    };

    for (int i = 0; i < 6; ++i) {
        warna(C_MUTED); cout << "  " << B_V << "  ";
        warna(i == 5 ? C_YELLOW : C_GREEN); cout << SYM_DOT << " ";
        warna(i == 5 ? C_YELLOW : C_WHITE); cout << rataKiri(infoPembeli[i], 47);
        warna(C_MUTED); cout << " " << B_V << "  " << B_V << "  ";
        warna(i == 5 ? C_YELLOW : C_CYAN);  cout << SYM_DOT << " ";
        warna(i == 5 ? C_YELLOW : C_WHITE); cout << rataKiri(infoAdmin[i], 47);
        warna(C_MUTED); cout << " " << B_V << "\n";
    }

    cout << "  " << dasar << "  " << dasar << "\n\n";

    // Baris Keluar Lebar Penuh 110 Karakter (+ 2 margin = 112)
    warna(C_MUTED);
    cout << "  " << B_TL << ulangChar(B_H, 108) << B_TR << "\n";
    cout << "  " << B_V << "  ";
    warna(C_RED);   cout << "[0] ";
    warna(C_WHITE); cout << rataKiri("Simpan Seluruh Database & Tutup Aplikasi", 66);
    warna(C_MUTED); cout << rataKanan("Total Transaksi Tercatat: " + keString((long long)riwayat.size()) + " Nota  ", 36);
    cout << B_V << "\n";
    cout << "  " << B_BL << ulangChar(B_H, 108) << B_BR << "\n";
    warna(C_RESET);
}

int main() {
    siapkanLayarKonsol();

    if (!bacaDatabase()) {
        muatDataContoh();
        simpanDatabase();
    }

    while (true) {
        renderGerbangUtama();
        cout << "\n";
        int peran = (int)bacaAngka("Pilih Akses Masuk [1=Pembeli | 2=Admin | 0=Keluar]", 0, 2);

        if (peran == 1) {
            jalankanPortalPembeli();
        } else if (peran == 2) {
            jalankanPortalAdmin();
        } else {
            simpanDatabase();
            bersihkanLayar();
            renderHeader("APLIKASI DITUTUP");
            kotakPesan("TERSIMPAN", "Seluruh data stok & barang berhasil disimpan ke '" + NAMA_FILE_DB + "'. Terima kasih!", C_GREEN);
            cout << "\n";
            return 0;
        }
    }
}
