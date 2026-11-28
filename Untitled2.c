/*
 * CPU Süreç Zamanlayýcý Simülasyonu: FCFS, SJF (kesintisiz), Round Robin
 * Kýsýtlar: yalnýzca stdio.h, struct yok, malloc/free yok.
 *
 * Girdi formatý (scanf ile okunur; dosyadan okutmak için: ./zamanlayici < girdi.txt):
 *   n quantum
 *   gelis_1 cpu_1
 *   ...
 *   gelis_n cpu_n
 * Süreç numaralarý 1..n olarak giriþteki sýraya göre verilir.
 *
 * Not: Çýktý metinleri, konsol karakter sorunu çýkmasýn diye Türkçe karaktersiz yazýlmýþtýr.
 */
#include <stdio.h>

#define MAX     20      /* en fazla süreç sayýsý */
#define MAXBLOK 1000    /* Gantt þemasýndaki en fazla blok sayýsý */
#define SATIR   6       /* Gantt þemasýnda satýr baþýna blok sayýsý */

/* ---- Global deðiþkenler (sayaçlar ve ortak diziler; hocadan izin alýndý) ---- */
int n, quantum;                 /* süreç sayýsý ve zaman dilimi */
int gelis[MAX], cpu[MAX];       /* paralel diziler: girdi (algoritmalar deðiþtirmez) */
int kalan[MAX], bitis[MAX];     /* paralel diziler: algoritmanýn çalýþma verisi */

int gProc[MAXBLOK];             /* Gantt: blok sahibi (0..n-1, boþta için -1) */
int gBas[MAXBLOK], gSon[MAXBLOK];   /* Gantt: blok baþlangýç ve bitiþ zamaný */
int gSayi;                      /* Gantt: blok sayýsý */
int baglam;                     /* baðlam deðiþimi sayacý */
int sonProc;                    /* Gantt'a eklenen son SÜREÇ bloðunun sahibi (-1: yok) */

/* ======================================================================
 * ORTAK FONKSÝYONLAR
 * ====================================================================== */

/* Yazan: Çaðdaþ Yalýn
 * Sistemi sýfýrlar: kalan süreleri CPU süresine eþitler, bitiþleri ve
 * Gantt/baðlam sayaçlarýný temizler. Her algoritmadan önce çaðrýlýr. */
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

/* Yazan: Çaðdaþ Yalýn
 * Süreç listesini scanf ile okur ve geçerliliðini denetler.
 * Baþarýlýysa 1, hatalýysa 0 döndürür. */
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
 * Gantt þemasýna bir blok ekler. proc = -1 ise boþta bloðudur.
 * Baðlam deðiþimi kuralý: süreç bloðu, önceki SÜREÇ bloðundan farklýysa
 * sayaç artar; ilk süreç ve boþta bloklarý sayýlmaz. */
void gantEkle(int proc, int bas, int son)
{
    if (gSayi >= MAXBLOK) return;           /* dizi taþmasýný önler */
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

/* Yazan: Çaðdaþ Yalýn
 * Bitmemiþ süreçler arasýnda en erken geliþ zamanýný döndürür.
 * CPU boþta kaldýðýnda saatin nereye ilerleyeceðini belirler. */
int enErkenGelis(void)
{
    int i, en = -1;
    for (i = 0; i < n; i++)
        if (kalan[i] > 0 && (en == -1 || gelis[i] < en))
            en = gelis[i];
    return en;
}

/* Yazan: Kaan Nafi Demir
 * Gantt þemasýný yazar; her satýrda en fazla SATIR blok bulunur. */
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
 * Sonuç tablosunu süreç numarasý sýrasýyla yazar.
 * Dönüþ = bitiþ - geliþ, bekleme = dönüþ - CPU süresi. */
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
 * Ýki sonucu (ortalama bekleme, ortalama dönüþ) tek return ile
 * döndürmek mümkün olmadýðýndan, sonuçlarý adresle (pointer) verir.
 * Çaðýran taraftaki iki deðiþken bu fonksiyon içinde deðiþir. */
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
 * static yerel deðiþken örneði: sayac kapsamý yalnýzca bu fonksiyondur
 * (dýþarýdan görünmez) ama ömrü program boyuncadýr; çaðrýlar arasýnda
 * deðerini korur. Algoritmanýn kaçýncý çalýþtýrma olduðunu verir. */
int calistirmaNo(void)
{
    static int sayac = 0;
    sayac++;
    return sayac;
}

/* Yazan: Yunus Kaan Uçarkaya
 * Bir algoritmanýn çýktýsýný yazar: baþlýk, Gantt, tablo, özet.
 * tur: 1=FCFS, 2=SJF, 3=Round Robin. Ortalama bekleme süresini,
 * karþýlaþtýrmada kullanýlmak üzere *ortBek adresine yazar. */
void raporYaz(int tur, double *ortBek)
{
    double ortDon;      /* yerel: yalnýzca bu fonksiyonda gerekli */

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
 * Üç algoritmanýn ortalama bekleme sürelerini yan yana yazar ve en
 * düþüðü belirtir. Dizi adresle geldiði için içeriðe eriþir (okuma).
 * Eþitlikte sýradaki ilk algoritma (FCFS, SJF, RR) seçilir. */
void karsilastir(double ort[])
{
    int i, en = 0;
    printf("\n==== KARSILASTIRMA (ortalama bekleme) ====\n");
    printf("FCFS: %.2f   SJF: %.2f   RR: %.2f\n", ort[0], ort[1], ort[2]);
    for (i = 1; i < 3; i++)
        if (ort[i] < ort[en])       /* < sayesinde eþitlikte ilk olan kalýr */
            en = i;
    printf("En dusuk: ");
    if (en == 0)      printf("FCFS\n");
    else if (en == 1) printf("SJF\n");
    else              printf("Round Robin\n");
}

/* ======================================================================
 * ALGORÝTMALAR
 * ====================================================================== */

/* Yazan: Çaðdaþ Yalýn
 * Süreç numaralarýný geliþ zamanýna göre (eþitlikte küçük numara önce)
 * sýralayýp sira[] dizisine yazar. Dizi adresle geçtiði için çaðýranýn
 * dizisi doðrudan deðiþir. Orijinal gelis[] ve cpu[] bozulmaz. */
void fcfsSiraOlustur(int sira[])
{
    int i, j, anahtar;
    for (i = 0; i < n; i++)
        sira[i] = i;
    for (i = 1; i < n; i++) {           /* eklemeli sýralama (kararlý) */
        anahtar = sira[i];
        j = i - 1;
        while (j >= 0 && gelis[sira[j]] > gelis[anahtar]) {
            sira[j + 1] = sira[j];
            j--;
        }
        sira[j + 1] = anahtar;
    }
}

/* Yazan: Çaðdaþ Yalýn
 * FCFS: süreçler geliþ sýrasýyla kesintisiz çalýþýr. CPU boþta
 * kalýrsa saat sürecin geliþine ilerletilir ve BOS bloðu eklenir. */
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
 * SJF (kesintisiz): CPU boþaldýðýnda gelmiþ ve bitmemiþ süreçlerden
 * CPU süresi en kýsa olaný seçer. Eþitlikte geliþ zamaný erken, o da
 * eþitse numarasý küçük olan seçilir (döngü artan numarayla ve
 * kesin karþýlaþtýrmayla ilerlediði için numara kuralý kendiliðinden saðlanýr). */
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
        if (sec == -1) {                /* gelmiþ süreç yok: boþta */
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
 * Round Robin: süreçler P1..Pn sýrasýyla dolaþýlýr; sýrasý gelen
 * süreç gelmiþ ve bitmemiþse en fazla quantum kadar çalýþýr, deðilse
 * atlanýr. Bir turda hiçbir süreç çalýþmadýysa boþta kuralý uygulanýr
 * ve yeni tur P1'den baþlar. */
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
        if (!calisti && biten < n) {    /* tur boþ geçti: boþta */
            gec = enErkenGelis();
            gantEkle(-1, t, gec);
            t = gec;
        }
    }
}

/* ======================================================================
 * ANA PROGRAM (grup birlikte yazdý)
 * ====================================================================== */
int main(void)
{
    double ort[3];      /* yerel dizi: üç algoritmanýn ortalama bekleme süreleri */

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
