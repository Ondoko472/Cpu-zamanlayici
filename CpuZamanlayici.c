/*
 * CPU Süreç Zamanlayıcı Simülasyonu: FCFS, SJF (kesintisiz), Round Robin
 * Kısıtlar: yalnızca stdio.h, struct yok, malloc/free yok.
 *
 * Girdi formatı (scanf ile okunur; dosyadan okutmak için: ./zamanlayici < girdi.txt):
 *   n quantum
 *   gelis_1 cpu_1
 *   ...
 *   gelis_n cpu_n
 * Süreç numaraları 1..n olarak girişteki sıraya göre verilir.
 *
 * Not: Çıktı metinleri, konsol karakter sorunu çıkmasın diye Türkçe karaktersiz yazılmıştır.
 */
#include <stdio.h>

#define MAX     20      /* en fazla süreç sayısı */
#define MAXBLOK 1000    /* Gantt şemasındaki en fazla blok sayısı */
#define SATIR   6       /* Gantt şemasında satır başına blok sayısı */

/* ---- Global değişkenler (sayaçlar ve ortak diziler; hocadan izin alındı) ---- */
int n, quantum;                 /* süreç sayısı ve zaman dilimi */
int gelis[MAX], cpu[MAX];       /* paralel diziler: girdi (algoritmalar değiştirmez) */
int kalan[MAX], bitis[MAX];     /* paralel diziler: algoritmanın çalışma verisi */

int gProc[MAXBLOK];             /* Gantt: blok sahibi (0..n-1, boşta için -1) */
int gBas[MAXBLOK], gSon[MAXBLOK];   /* Gantt: blok başlangıç ve bitiş zamanı */
int gSayi;                      /* Gantt: blok sayısı */
int baglam;                     /* bağlam değişimi sayacı */
int sonProc;                    /* Gantt'a eklenen son SÜREÇ bloğunun sahibi (-1: yok) */

/* ======================================================================
 * ORTAK FONKSİYONLAR
 * ====================================================================== */

/* Yazan: Çağdaş Yalın
 * Sistemi sıfırlar: kalan süreleri CPU süresine eşitler, bitişleri ve
 * Gantt/bağlam sayaçlarını temizler. Her algoritmadan önce çağrılır. */
void sistemSifirla(void)
{
    int i;
    for (i = 0; i < n; i++) {
        kalan[i] = cpu[i];
        bitis[i] = 0;
    }
    gSayi = 0;
    baglam = 0;
    sonProc = -1;
}

/* Yazan: Çağdaş Yalın
 * Süreç listesini scanf ile okur ve geçerliliğini denetler.
 * Başarılıysa 1, hatalıysa 0 döndürür. */
int girdiOku(void)
{
    int i;
    if (scanf("%d %d", &n, &quantum) != 2) return 0;
    if (n < 1 || n > MAX || quantum < 1) return 0;
    for (i = 0; i < n; i++) {
        if (scanf("%d %d", &gelis[i], &cpu[i]) != 2) return 0;
        if (gelis[i] < 0 || cpu[i] < 1) return 0;
    }
    return 1;
}

/* Yazan: Kaan Nafi Demir
 * Gantt şemasına bir blok ekler. proc = -1 ise boşta bloğudur.
 * Bağlam değişimi kuralı: süreç bloğu, önceki SÜREÇ bloğundan farklıysa
 * sayaç artar; ilk süreç ve boşta blokları sayılmaz. */
void gantEkle(int proc, int bas, int son)
{
    if (gSayi >= MAXBLOK) return;           /* dizi taşmasını önler */
    if (proc >= 0) {
        if (sonProc != -1 && sonProc != proc)
            baglam++;
        sonProc = proc;
    }
    gProc[gSayi] = proc;
    gBas[gSayi] = bas;
    gSon[gSayi] = son;
    gSayi++;
}

/* Yazan: Çağdaş Yalın
 * Bitmemiş süreçler arasında en erken geliş zamanını döndürür.
 * CPU boşta kaldığında saatin nereye ilerleyeceğini belirler. */
int enErkenGelis(void)
{
    int i, en = -1;
    for (i = 0; i < n; i++)
        if (kalan[i] > 0 && (en == -1 || gelis[i] < en))
            en = gelis[i];
    return en;
}

/* Yazan: Kaan Nafi Demir
 * Gantt şemasını yazar; her satırda en fazla SATIR blok bulunur. */
void gantYazdir(void)
{
    int i;
    printf("Gantt:\n");
    for (i = 0; i < gSayi; i++) {
        if (gProc[i] < 0)
            printf("[BOS %d-%d] ", gBas[i], gSon[i]);
        else
            printf("[P%d %d-%d] ", gProc[i] + 1, gBas[i], gSon[i]);
        if ((i + 1) % SATIR == 0 || i == gSayi - 1)
            printf("\n");
    }
}

/* Yazan: Yunus Kaan Uçarkaya
 * Sonuç tablosunu süreç numarası sırasıyla yazar.
 * Dönüş = bitiş - geliş, bekleme = dönüş - CPU süresi. */
void tabloYazdir(void)
{
    int i, donus, bekleme;
    printf("\nNo  Gelis  CPU  Bitis  Donus  Bekleme\n");
    for (i = 0; i < n; i++) {
        donus = bitis[i] - gelis[i];
        bekleme = donus - cpu[i];
        printf("P%-2d %5d %4d %6d %6d %8d\n",
               i + 1, gelis[i], cpu[i], bitis[i], donus, bekleme);
    }
}

/* Yazan: Yunus Kaan Uçarkaya
 * İki sonucu (ortalama bekleme, ortalama dönüş) tek return ile
 * döndürmek mümkün olmadığından, sonuçları adresle (pointer) verir.
 * Çağıran taraftaki iki değişken bu fonksiyon içinde değişir. */
void ortalamalar(double *ortBek, double *ortDon)
{
    int i, topBek = 0, topDon = 0;
    for (i = 0; i < n; i++) {
        topDon += bitis[i] - gelis[i];
        topBek += bitis[i] - gelis[i] - cpu[i];
    }
    *ortBek = (double)topBek / n;
    *ortDon = (double)topDon / n;
}

/* Yazan: Yunus Kaan Uçarkaya
 * static yerel değişken örneği: sayac kapsamı yalnızca bu fonksiyondur
 * (dışarıdan görünmez) ama ömrü program boyuncadır; çağrılar arasında
 * değerini korur. Algoritmanın kaçıncı çalıştırma olduğunu verir. */
int calistirmaNo(void)
{
    static int sayac = 0;
    sayac++;
    return sayac;
}

/* Yazan: Yunus Kaan Uçarkaya
 * Bir algoritmanın çıktısını yazar: başlık, Gantt, tablo, özet.
 * tur: 1=FCFS, 2=SJF, 3=Round Robin. Ortalama bekleme süresini,
 * karşılaştırmada kullanılmak üzere *ortBek adresine yazar. */
void raporYaz(int tur, double *ortBek)
{
    double ortDon;      /* yerel: yalnızca bu fonksiyonda gerekli */

    printf("\n==== %d) ", calistirmaNo());
    if (tur == 1)      printf("FCFS");
    else if (tur == 2) printf("SJF (kesintisiz)");
    else               printf("Round Robin (quantum=%d)", quantum);
    printf(" ====\n");

    gantYazdir();
    tabloYazdir();
    ortalamalar(ortBek, &ortDon);
    printf("\nOrtalama bekleme : %.2f\n", *ortBek);
    printf("Ortalama donus   : %.2f\n", ortDon);
    printf("Baglam degisimi  : %d\n", baglam);
}

/* Yazan: Kaan Nafi Demir
 * Üç algoritmanın ortalama bekleme sürelerini yan yana yazar ve en
 * düşüğü belirtir. Dizi adresle geldiği için içeriğe erişir (okuma).
 * Eşitlikte sıradaki ilk algoritma (FCFS, SJF, RR) seçilir. */
void karsilastir(double ort[])
{
    int i, en = 0;
    printf("\n==== KARSILASTIRMA (ortalama bekleme) ====\n");
    printf("FCFS: %.2f   SJF: %.2f   RR: %.2f\n", ort[0], ort[1], ort[2]);
    for (i = 1; i < 3; i++)
        if (ort[i] < ort[en])       /* < sayesinde eşitlikte ilk olan kalır */
            en = i;
    printf("En dusuk: ");
    if (en == 0)      printf("FCFS\n");
    else if (en == 1) printf("SJF\n");
    else              printf("Round Robin\n");
}

/* ======================================================================
 * ALGORİTMALAR
 * ====================================================================== */

/* Yazan: Çağdaş Yalın
 * Süreç numaralarını geliş zamanına göre (eşitlikte küçük numara önce)
 * sıralayıp sira[] dizisine yazar. Dizi adresle geçtiği için çağıranın
 * dizisi doğrudan değişir. Orijinal gelis[] ve cpu[] bozulmaz. */
void fcfsSiraOlustur(int sira[])
{
    int i, j, anahtar;
    for (i = 0; i < n; i++)
        sira[i] = i;
    for (i = 1; i < n; i++) {           /* eklemeli sıralama (kararlı) */
        anahtar = sira[i];
        j = i - 1;
        while (j >= 0 && gelis[sira[j]] > gelis[anahtar]) {
            sira[j + 1] = sira[j];
            j--;
        }
        sira[j + 1] = anahtar;
    }
}

/* Yazan: Çağdaş Yalın
 * FCFS: süreçler geliş sırasıyla kesintisiz çalışır. CPU boşta
 * kalırsa saat sürecin gelişine ilerletilir ve BOS bloğu eklenir. */
void fcfs(void)
{
    int sira[MAX];
    int t = 0, k, i;

    fcfsSiraOlustur(sira);
    for (k = 0; k < n; k++) {
        i = sira[k];
        if (t < gelis[i]) {
            gantEkle(-1, t, gelis[i]);
            t = gelis[i];
        }
        gantEkle(i, t, t + cpu[i]);
        t += cpu[i];
        kalan[i] = 0;
        bitis[i] = t;
    }
}

/* Yazan: Yunus Kaan Uçarkaya
 * SJF (kesintisiz): CPU boşaldığında gelmiş ve bitmemiş süreçlerden
 * CPU süresi en kısa olanı seçer. Eşitlikte geliş zamanı erken, o da
 * eşitse numarası küçük olan seçilir (döngü artan numarayla ve
 * kesin karşılaştırmayla ilerlediği için numara kuralı kendiliğinden sağlanır). */
void sjf(void)
{
    int t = 0, biten = 0, i, sec, gec;

    while (biten < n) {
        sec = -1;
        for (i = 0; i < n; i++) {
            if (kalan[i] > 0 && gelis[i] <= t) {
                if (sec == -1 || cpu[i] < cpu[sec] ||
                    (cpu[i] == cpu[sec] && gelis[i] < gelis[sec]))
                    sec = i;
            }
        }
        if (sec == -1) {                /* gelmiş süreç yok: boşta */
            gec = enErkenGelis();
            gantEkle(-1, t, gec);
            t = gec;
            continue;
        }
        gantEkle(sec, t, t + cpu[sec]);
        t += cpu[sec];
        kalan[sec] = 0;
        bitis[sec] = t;
        biten++;
    }
}

/* Yazan: Kaan Nafi Demir
 * Round Robin: süreçler P1..Pn sırasıyla dolaşılır; sırası gelen
 * süreç gelmiş ve bitmemişse en fazla quantum kadar çalışır, değilse
 * atlanır. Bir turda hiçbir süreç çalışmadıysa boşta kuralı uygulanır
 * ve yeni tur P1'den başlar. */
void roundRobin(void)
{
    int t = 0, biten = 0, i, calisti, sure, gec;

    while (biten < n) {
        calisti = 0;
        for (i = 0; i < n; i++) {
            if (kalan[i] > 0 && gelis[i] <= t) {
                sure = (kalan[i] < quantum) ? kalan[i] : quantum;
                gantEkle(i, t, t + sure);
                t += sure;
                kalan[i] -= sure;
                if (kalan[i] == 0) {
                    bitis[i] = t;
                    biten++;
                }
                calisti = 1;
            }
        }
        if (!calisti && biten < n) {    /* tur boş geçti: boşta */
            gec = enErkenGelis();
            gantEkle(-1, t, gec);
            t = gec;
        }
    }
}

/* ======================================================================
 * ANA PROGRAM (grup birlikte yazdı)
 * ====================================================================== */
int main(void)
{
    double ort[3];      /* yerel dizi: üç algoritmanın ortalama bekleme süreleri */

    if (!girdiOku()) {
        printf("Hatali girdi.\n");
        return 1;
    }

    sistemSifirla();
    fcfs();
    raporYaz(1, &ort[0]);

    sistemSifirla();
    sjf();
    raporYaz(2, &ort[1]);

    sistemSifirla();
    roundRobin();
    raporYaz(3, &ort[2]);

    karsilastir(ort);
    return 0;
}
