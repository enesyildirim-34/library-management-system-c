#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define MAX_AD_SOYAD_UZUNLUK 63
#define MAX_KITAP_ADI_UZUNLUK 127
#define MAX_ISBN_UZUNLUK 14
#define MAX_ETIKET_NO_UZUNLUK (MAX_ISBN_UZUNLUK + 5)
#define MAX_OGRENCI_NO_UZUNLUK 9
#define MAX_DOSYA_YOLU_UZUNLUK 255
#define MAX_SATIR_UZUNLUK 1023
#define MAX_DURUM_UZUNLUK (MAX_OGRENCI_NO_UZUNLUK + 7)

const char* YAZARLAR_DOSYASI = "yazarlar.csv";
const char* OGRENCILER_DOSYASI = "Ogrenciler.csv";
const char* KITAPLAR_ANA_DOSYASI = "KitaplarAna.csv";
const char* KITAP_KOPYALARI_DOSYASI = "KitapKopyalari.csv";
const char* KITAP_YAZAR_DOSYASI = "KitapYazar.csv";
const char* ODUNC_ISLEMLERI_DOSYASI = "OduncIslemleri.csv";

typedef struct yazar_dugumu {
    int yazar_id;
    char yazar_ad[MAX_AD_SOYAD_UZUNLUK];
    char yazar_soyad[MAX_AD_SOYAD_UZUNLUK];
    struct yazar_dugumu *sonraki_yazar;
    int olusturulma_saniyesi;
} yazar_bilgisi;

typedef struct ogrenci_dugumu {
    char ogrenci_ad[MAX_AD_SOYAD_UZUNLUK];
    char ogrenci_soyad[MAX_AD_SOYAD_UZUNLUK];
    int kutuphane_puani;
    char ogrenci_numarasi[MAX_OGRENCI_NO_UZUNLUK];
    struct ogrenci_dugumu *sonraki_ogrenci;
    struct ogrenci_dugumu *onceki_ogrenci;
    long long son_islem_zamani_ms;
} ogrenci_bilgisi;

typedef struct kitap_kopyasi_dugumu {
    char etiket_numarasi[MAX_ETIKET_NO_UZUNLUK];
    char durum[MAX_DURUM_UZUNLUK];
    struct kitap_kopyasi_dugumu *sonraki_kopya;
    char eklendigi_gun[3];
} kitap_kopyasi_bilgisi;

typedef struct kitap_dugumu {
    char kitap_ad[MAX_KITAP_ADI_UZUNLUK];
    char isbn_numarasi[MAX_ISBN_UZUNLUK];
    int kopya_adedi;
    kitap_kopyasi_bilgisi *kopyalarin_listesi;
    struct kitap_dugumu *sonraki_kitap;
    char dil_kodu[6];
} kitap_bilgisi;

typedef struct kitap_yazar_iliskisi {
    char kitap_isbn_no[MAX_ISBN_UZUNLUK];
    int yazar_kimlik_id;
    short iliski_onceligi;
} kitap_yazar_eslesmesi;

typedef struct odunc_islem_kaydi_dugumu {
    char ogrenci_no_islem[MAX_OGRENCI_NO_UZUNLUK];
    char kitap_etiket_no_islem[MAX_ETIKET_NO_UZUNLUK];
    int islem_turu_kodu;
    char islem_tarihi_str[11];
    struct odunc_islem_kaydi_dugumu *sonraki_islem_kaydi;
    char islem_yapan_terminal_id[10];
} odunc_kayit_bilgisi;

void stringi_kucuk_harfe_cevir_manuel(char *str) {
    if (!str) return;
    for (int i = 0; str[i]; i++) {
        if (str[i] >= 'A' && str[i] <= 'Z') {
            str[i] = str[i] - 'A' + 'a';
        }
    }
}

void satir_sonu_karakterlerini_temizle_ozel(char *satir) {
    if (!satir) return;
    int uzunluk = 0;
    while (satir[uzunluk] != '\0' && uzunluk < MAX_SATIR_UZUNLUK) {
        uzunluk++;
    }
    while (uzunluk > 0 && (satir[uzunluk - 1] == '\n' || satir[uzunluk - 1] == '\r')) {
        satir[--uzunluk] = '\0';
    }
}

void kullanicidan_veri_al_ozel(const char *bilgi_mesaji, char *alinan_veri, int maksimum_uzunluk) {
    printf("%s: ", bilgi_mesaji);
    fflush(stdout);
    if (fgets(alinan_veri, maksimum_uzunluk, stdin) != NULL) {
        size_t len = strnlen(alinan_veri, maksimum_uzunluk);
        if (len > 0 && alinan_veri[len - 1] == '\n') {
            alinan_veri[len - 1] = '\0';
        } else if (len == (size_t)maksimum_uzunluk - 1 && alinan_veri[len -1] != '\n') {
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
        }
    } else {
        alinan_veri[0] = '\0';
        clearerr(stdin);
    }
    satir_sonu_karakterlerini_temizle_ozel(alinan_veri);
}

int kullanicidan_sayi_al_ozel(const char *bilgi_mesaji) {
    char tampon[50];
    long sayi_uzun;
    char *son_karakter;
    while (1) {
        kullanicidan_veri_al_ozel(bilgi_mesaji, tampon, sizeof(tampon));
        if (tampon[0] == '\0') {
            printf("Giris yapilmadi. Lutfen bir sayi girin.\n");
            continue;
        }
        sayi_uzun = strtol(tampon, &son_karakter, 10);
        if (son_karakter == tampon || (*son_karakter != '\0' && *son_karakter != '\n' && *son_karakter != '\r') ) {
            printf("Hatali giris: '%s' gecerli bir tam sayi degil. Lutfen sadece rakam kullanin.\n", tampon);
        } else {
             if (sayi_uzun > 2147483647 || sayi_uzun < -2147483648) {
                 printf("Girdiginiz sayi cok buyuk veya cok kucuk. Lutfen gecerli bir aralikta girin.\n");
            } else {
                return (int)sayi_uzun;
            }
        }
    }
}

int string_karsilastir_manuel(const char *str1, const char *str2, int case_sensitive) {
    if (!str1 && !str2) return 0;
    if (!str1) return -1;
    if (!str2) return 1;
    unsigned char c1, c2;
    while (*str1 && *str2) {
        c1 = (unsigned char)*str1;
        c2 = (unsigned char)*str2;
        if (!case_sensitive) {
            if (c1 >= 'A' && c1 <= 'Z') c1 += ('a' - 'A');
            if (c2 >= 'A' && c2 <= 'Z') c2 += ('a' - 'A');
        }
        if (c1 < c2) return -1;
        if (c1 > c2) return 1;
        str1++;
        str2++;
    }
    if (*str1) return 1;
    if (*str2) return -1;
    return 0;
}

void string_kopyala_guvenli(char *hedef, const char *kaynak, size_t hedef_boyutu) {
    if (!hedef || !kaynak || hedef_boyutu == 0) return;
    size_t i;
    for (i = 0; i < hedef_boyutu - 1 && kaynak[i] != '\0'; i++) {
        hedef[i] = kaynak[i];
    }
    hedef[i] = '\0';
}

int tarih_string_to_tm(const char* tarih_str, struct tm *zaman_tm) {
    if (tarih_str == NULL || zaman_tm == NULL) return 0;
    if (strlen(tarih_str) != 10) return 0;
    int gun, ay, yil;
    char gun_str[3] = {0}, ay_str[3] = {0}, yil_str[5] = {0};
    int parca = 0;
    int parca_idx = 0;
    for(int i=0; tarih_str[i] != '\0'; ++i) {
        if (tarih_str[i] == '-') {
            parca++;
            parca_idx = 0;
            if (parca > 2) return 0;
            continue;
        }
        if (!isdigit(tarih_str[i])) return 0;
        if (parca == 0) {
            if (parca_idx < 2) gun_str[parca_idx++] = tarih_str[i]; else return 0;
        } else if (parca == 1) {
            if (parca_idx < 2) ay_str[parca_idx++] = tarih_str[i]; else return 0;
        } else {
            if (parca_idx < 4) yil_str[parca_idx++] = tarih_str[i]; else return 0;
        }
    }
    if (parca != 2) return 0;
    gun = atoi(gun_str);
    ay = atoi(ay_str);
    yil = atoi(yil_str);
    if (gun < 1 || gun > 31 || ay < 1 || ay > 12 || yil < 1900 || yil > 2200) {
        return 0;
    }
    zaman_tm->tm_mday = gun;
    zaman_tm->tm_mon = ay - 1;
    zaman_tm->tm_year = yil - 1900;
    zaman_tm->tm_hour = 12;
    zaman_tm->tm_min = 0;
    zaman_tm->tm_sec = 0;
    zaman_tm->tm_isdst = -1;
    if (mktime(zaman_tm) == -1) {
        return 0;
    }
    return 1;
}

double gun_farki_hesapla(struct tm zaman1, struct tm zaman2) {
    time_t t1 = mktime(&zaman1);
    time_t t2 = mktime(&zaman2);
    if (t1 == (time_t)-1 || t2 == (time_t)-1) {
        return -999999.0;
    }
    return difftime(t2, t1) / (60.0 * 60.0 * 24.0);
}

void guncel_tarihi_al_string(char *tarih_buffer, size_t buffer_boyutu) {
    time_t simdi = time(NULL);
    struct tm *yerel_zaman = localtime(&simdi);
    if (yerel_zaman != NULL && tarih_buffer != NULL && buffer_boyutu >= 11) {
        snprintf(tarih_buffer, buffer_boyutu, "%02d-%02d-%04d",
                 yerel_zaman->tm_mday, yerel_zaman->tm_mon + 1, yerel_zaman->tm_year + 1900);
    } else if (tarih_buffer != NULL && buffer_boyutu > 0) {
        tarih_buffer[0] = '\0';
    }
}

int sonraki_yazar_id_getir(yazar_bilgisi *liste_basi) {
    int maks_id = 0;
    for (yazar_bilgisi *gecici = liste_basi; gecici != NULL; gecici = gecici->sonraki_yazar) {
        if (gecici->yazar_id > maks_id) maks_id = gecici->yazar_id;
    }
    return maks_id + 1;
}

yazar_bilgisi* yazarlari_diskten_bellege_al(const char *dosya_adi) {
    yazar_bilgisi *yeni_liste_basi = NULL;
    FILE *dosya = fopen(dosya_adi, "r");
    if (!dosya) {
        printf("Bilgi: '%s' yazar dosyasi bulunamadi. Ilk calistirma olabilir.\n", dosya_adi);
        return NULL;
    }
    char satir[MAX_SATIR_UZUNLUK];
    int satir_no = 0;
    while (fgets(satir, sizeof(satir), dosya)) {
        satir_no++;
        satir_sonu_karakterlerini_temizle_ozel(satir);
        if (strlen(satir) < 3) continue;
        yazar_bilgisi *yeni_yazar = (yazar_bilgisi*)calloc(1, sizeof(yazar_bilgisi));
        if (!yeni_yazar) {
            fprintf(stderr, "HATA: Yazar icin bellek ayrılamadı (satir %d)!\n", satir_no);
            continue;
        }
        char *ptr = satir;
        char *virgul_sonrasi;
        int parca_no = 0;
        virgul_sonrasi = strchr(ptr, ',');
        if (virgul_sonrasi) {
            *virgul_sonrasi = '\0';
            yeni_yazar->yazar_id = atoi(ptr);
            ptr = virgul_sonrasi + 1;
            parca_no++;
        } else { free(yeni_yazar); continue; }
        virgul_sonrasi = strchr(ptr, ',');
        if (virgul_sonrasi) {
            *virgul_sonrasi = '\0';
            string_kopyala_guvenli(yeni_yazar->yazar_ad, ptr, MAX_AD_SOYAD_UZUNLUK);
            ptr = virgul_sonrasi + 1;
            parca_no++;
        } else { free(yeni_yazar); continue; }
        string_kopyala_guvenli(yeni_yazar->yazar_soyad, ptr, MAX_AD_SOYAD_UZUNLUK);
        parca_no++;
        if (parca_no == 3) {
            yeni_yazar->olusturulma_saniyesi = (int)time(NULL) + rand()%100;
            yeni_yazar->sonraki_yazar = NULL;
            if (yeni_liste_basi == NULL || yeni_yazar->yazar_id < yeni_liste_basi->yazar_id) {
                yeni_yazar->sonraki_yazar = yeni_liste_basi;
                yeni_liste_basi = yeni_yazar;
            } else {
                yazar_bilgisi *gezici = yeni_liste_basi;
                while (gezici->sonraki_yazar != NULL && gezici->sonraki_yazar->yazar_id < yeni_yazar->yazar_id) {
                    gezici = gezici->sonraki_yazar;
                }
                yeni_yazar->sonraki_yazar = gezici->sonraki_yazar;
                gezici->sonraki_yazar = yeni_yazar;
            }
        } else {
            fprintf(stderr, "UYARI: '%s' dosyasinda %d. satir hatali formatta, atlandi: [%s]\n", dosya_adi, satir_no, satir);
            free(yeni_yazar);
        }
    }
    fclose(dosya);
    printf("'%s' dosyasindan yazar bilgileri okundu.\n", dosya_adi);
    return yeni_liste_basi;
}

void yazarlari_bellekten_diske_yaz(const char *dosya_adi, yazar_bilgisi *liste_basi) {
    FILE *dosya = fopen(dosya_adi, "w");
    if (!dosya) {
        fprintf(stderr, "KRITIK HATA: '%s' dosyasi yazmak icin acilamadi!\n", dosya_adi);
        return;
    }
    for (yazar_bilgisi *gezici = liste_basi; gezici != NULL; gezici = gezici->sonraki_yazar) {
        fprintf(dosya, "%d,%s,%s\n", gezici->yazar_id, gezici->yazar_ad, gezici->yazar_soyad);
    }
    fclose(dosya);
}

yazar_bilgisi* yazar_ekle_fonksiyonu(yazar_bilgisi *liste_basi) {
    yazar_bilgisi *yeni_yazar = (yazar_bilgisi*)malloc(sizeof(yazar_bilgisi));
    if (!yeni_yazar) {
        fprintf(stderr, "Hata: Yeni yazar icin bellek ayrılamadı!\n");
        return liste_basi;
    }
    printf("\n--- Yeni Yazar Ekleme ---\n");
    kullanicidan_veri_al_ozel("Yazar Adi", yeni_yazar->yazar_ad, MAX_AD_SOYAD_UZUNLUK);
    kullanicidan_veri_al_ozel("Yazar Soyadi", yeni_yazar->yazar_soyad, MAX_AD_SOYAD_UZUNLUK);
    if (strlen(yeni_yazar->yazar_ad) == 0 || strlen(yeni_yazar->yazar_soyad) == 0) {
        printf("Hata: Yazar adi ve soyadi bos birakilamaz. Ekleme iptal.\n");
        free(yeni_yazar);
        return liste_basi;
    }
    yeni_yazar->yazar_id = sonraki_yazar_id_getir(liste_basi);
    yeni_yazar->olusturulma_saniyesi = (int)time(NULL);
    yeni_yazar->sonraki_yazar = NULL;
    if (liste_basi == NULL || yeni_yazar->yazar_id < liste_basi->yazar_id) {
        yeni_yazar->sonraki_yazar = liste_basi;
        liste_basi = yeni_yazar;
    } else {
        yazar_bilgisi *gezici = liste_basi;
        while (gezici->sonraki_yazar != NULL && gezici->sonraki_yazar->yazar_id < yeni_yazar->yazar_id) {
            gezici = gezici->sonraki_yazar;
        }
        yeni_yazar->sonraki_yazar = gezici->sonraki_yazar;
        gezici->sonraki_yazar = yeni_yazar;
    }
    printf("Yazar '%s %s' (ID: %d) basariyla eklendi.\n", yeni_yazar->yazar_ad, yeni_yazar->yazar_soyad, yeni_yazar->yazar_id);
    yazarlari_bellekten_diske_yaz(YAZARLAR_DOSYASI, liste_basi);
    return liste_basi;
}

void tum_yazarlari_goster(yazar_bilgisi *liste_basi) {
    printf("\n--- Kayitli Tum Yazarlar ---\n");
    if (!liste_basi) {
        printf("Sistemde kayitli yazar bulunmamaktadir.\n");
        return;
    }
    printf("-----------------------------------------------------\n");
    printf("| ID  | Yazar Adi                | Yazar Soyadi           |\n");
    printf("-----------------------------------------------------\n");
    for (yazar_bilgisi *g = liste_basi; g != NULL; g = g->sonraki_yazar) {
        printf("| %-3d | %-24.24s | %-22.22s |\n", g->yazar_id, g->yazar_ad, g->yazar_soyad);
    }
    printf("-----------------------------------------------------\n");
}

void kitap_yazar_listesinde_yazar_id_guncelle(kitap_yazar_eslesmesi **dizi_basi_ptr, int *dizi_boyutu_ptr, int silinen_yazar_id);

yazar_bilgisi* yazar_sil_fonksiyonu(yazar_bilgisi *liste_basi, kitap_yazar_eslesmesi **kitap_yazar_dizisi_ptr, int *kitap_yazar_sayisi_ptr) {
    printf("\n--- Yazar Silme ---\n");
    if (!liste_basi) {
        printf("Silinecek yazar bulunmamaktadir.\n");
        return NULL;
    }
    tum_yazarlari_goster(liste_basi);
    int silinecek_id = kullanicidan_sayi_al_ozel("Silmek istediginiz yazarın ID'si (0: Iptal)");
    if (silinecek_id == 0) {
        printf("Yazar silme iptal edildi.\n");
        return liste_basi;
    }
    yazar_bilgisi *gecici = liste_basi, *onceki = NULL;
    int bulundu = 0;
    while (gecici != NULL) {
        if (gecici->yazar_id == silinecek_id) {
            bulundu = 1;
            break;
        }
        onceki = gecici;
        gecici = gecici->sonraki_yazar;
    }
    if (!bulundu) {
        printf("Hata: %d ID'li yazar bulunamadi.\n", silinecek_id);
        return liste_basi;
    }
    if (onceki == NULL) liste_basi = gecici->sonraki_yazar;
    else onceki->sonraki_yazar = gecici->sonraki_yazar;
    printf("Yazar '%s %s' (ID: %d) silindi.\n", gecici->yazar_ad, gecici->yazar_soyad, gecici->yazar_id);
    free(gecici);
    kitap_yazar_listesinde_yazar_id_guncelle(kitap_yazar_dizisi_ptr, kitap_yazar_sayisi_ptr, silinecek_id);
    yazarlari_bellekten_diske_yaz(YAZARLAR_DOSYASI, liste_basi);
    return liste_basi;
}

yazar_bilgisi* yazar_guncelle_fonksiyonu(yazar_bilgisi *liste_basi) {
    printf("\n--- Yazar Guncelleme ---\n");
    if (!liste_basi) {
        printf("Guncellenecek yazar bulunmamaktadir.\n");
        return NULL;
    }
    tum_yazarlari_goster(liste_basi);
    int guncellenecek_id = kullanicidan_sayi_al_ozel("Guncellemek istediginiz yazarın ID'si (0: Iptal)");
    if (guncellenecek_id == 0) {
        printf("Yazar guncelleme iptal edildi.\n");
        return liste_basi;
    }
    yazar_bilgisi *bulunan_yazar = NULL;
    for (yazar_bilgisi *g = liste_basi; g != NULL; g = g->sonraki_yazar) {
        if (g->yazar_id == guncellenecek_id) {
            bulunan_yazar = g;
            break;
        }
    }
    if (!bulunan_yazar) {
        printf("Hata: %d ID'li yazar bulunamadi.\n", guncellenecek_id);
        return liste_basi;
    }
    printf("Yazar '%s %s' icin yeni bilgileri girin (Degistirmek istemiyorsaniz ENTER'a basin):\n",
           bulunan_yazar->yazar_ad, bulunan_yazar->yazar_soyad);
    char tampon[MAX_AD_SOYAD_UZUNLUK];
    kullanicidan_veri_al_ozel("Yeni Ad", tampon, MAX_AD_SOYAD_UZUNLUK);
    if (strlen(tampon) > 0) string_kopyala_guvenli(bulunan_yazar->yazar_ad, tampon, MAX_AD_SOYAD_UZUNLUK);
    kullanicidan_veri_al_ozel("Yeni Soyad", tampon, MAX_AD_SOYAD_UZUNLUK);
    if (strlen(tampon) > 0) string_kopyala_guvenli(bulunan_yazar->yazar_soyad, tampon, MAX_AD_SOYAD_UZUNLUK);
    printf("Yazar (ID: %d) bilgileri guncellendi.\n", bulunan_yazar->yazar_id);
    yazarlari_bellekten_diske_yaz(YAZARLAR_DOSYASI, liste_basi);
    return liste_basi;
}

void tum_yazarlari_bellekten_sil(yazar_bilgisi **liste_basi_adresi) {
    yazar_bilgisi *silinecek;
    while (*liste_basi_adresi != NULL) {
        silinecek = *liste_basi_adresi;
        *liste_basi_adresi = (*liste_basi_adresi)->sonraki_yazar;
        free(silinecek);
    }
}

int ogrenci_no_var_mi(ogrenci_bilgisi *liste_basi, const char* ogr_no) {
    for (ogrenci_bilgisi *g = liste_basi; g != NULL; g = g->sonraki_ogrenci) {
        if (string_karsilastir_manuel(g->ogrenci_numarasi, ogr_no, 1) == 0) return 1;
    }
    return 0;
}

void benzersiz_ogrenci_no_uret(ogrenci_bilgisi *liste_basi, char *numara_buffer) {
    do {
        for (int i = 0; i < 8; ++i) numara_buffer[i] = (rand() % 10) + '0';
        numara_buffer[8] = '\0';
    } while (ogrenci_no_var_mi(liste_basi, numara_buffer));
}

ogrenci_bilgisi* ogrencileri_diskten_bellege_al(const char *dosya_adi, ogrenci_bilgisi **liste_sonu_adresi) {
    ogrenci_bilgisi *yeni_liste_basi = NULL;
    *liste_sonu_adresi = NULL;
    FILE *dosya = fopen(dosya_adi, "r");
    if (!dosya) {
        printf("Bilgi: '%s' ogrenci dosyasi bulunamadi.\n", dosya_adi);
        return NULL;
    }
    char satir[MAX_SATIR_UZUNLUK];
    int satir_no = 0;
    while (fgets(satir, sizeof(satir), dosya)) {
        satir_no++;
        satir_sonu_karakterlerini_temizle_ozel(satir);
        if (strlen(satir) < 7) continue;
        ogrenci_bilgisi *yeni_ogrenci = (ogrenci_bilgisi*)calloc(1, sizeof(ogrenci_bilgisi));
        if (!yeni_ogrenci) { fprintf(stderr, "HATA: Ogrenci bellek (satir %d)!\n", satir_no); continue; }
        char *ogrno_str = strtok(satir, ","); char *ad_str = strtok(NULL, ",");
        char *soyad_str = strtok(NULL, ","); char *puan_str = strtok(NULL, "\n");
        if (ogrno_str && ad_str && soyad_str && puan_str) {
            string_kopyala_guvenli(yeni_ogrenci->ogrenci_numarasi, ogrno_str, MAX_OGRENCI_NO_UZUNLUK);
            string_kopyala_guvenli(yeni_ogrenci->ogrenci_ad, ad_str, MAX_AD_SOYAD_UZUNLUK);
            string_kopyala_guvenli(yeni_ogrenci->ogrenci_soyad, soyad_str, MAX_AD_SOYAD_UZUNLUK);
            yeni_ogrenci->kutuphane_puani = atoi(puan_str);
            yeni_ogrenci->son_islem_zamani_ms = (long long)time(NULL) * 1000 + rand()%1000;
            yeni_ogrenci->sonraki_ogrenci = NULL; yeni_ogrenci->onceki_ogrenci = NULL;
            if (yeni_liste_basi == NULL) {
                yeni_liste_basi = yeni_ogrenci; *liste_sonu_adresi = yeni_ogrenci;
            } else {
                (*liste_sonu_adresi)->sonraki_ogrenci = yeni_ogrenci;
                yeni_ogrenci->onceki_ogrenci = *liste_sonu_adresi;
                *liste_sonu_adresi = yeni_ogrenci;
            }
        } else { fprintf(stderr, "UYARI: '%s' %d. satir hatali.\n", dosya_adi, satir_no); free(yeni_ogrenci); }
    }
    fclose(dosya);
    printf("'%s' dosyasindan ogrenci bilgileri okundu.\n", dosya_adi);
    return yeni_liste_basi;
}

void ogrencileri_bellekten_diske_yaz(const char *dosya_adi, ogrenci_bilgisi *liste_basi) {
    FILE *dosya = fopen(dosya_adi, "w");
    if (!dosya) { fprintf(stderr, "KRITIK HATA: '%s' acilamadi!\n", dosya_adi); return; }
    for (ogrenci_bilgisi *g = liste_basi; g != NULL; g = g->sonraki_ogrenci) {
        fprintf(dosya, "%s,%s,%s,%d\n", g->ogrenci_numarasi, g->ogrenci_ad, g->ogrenci_soyad, g->kutuphane_puani);
    }
    fclose(dosya);
}

ogrenci_bilgisi* ogrenci_ekle_fonksiyonu(ogrenci_bilgisi *liste_basi, ogrenci_bilgisi **liste_sonu_adresi) {
    ogrenci_bilgisi *yeni_ogrenci = (ogrenci_bilgisi*)malloc(sizeof(ogrenci_bilgisi));
    if (!yeni_ogrenci) { fprintf(stderr, "Hata: Ogrenci bellek!\n"); return liste_basi; }
    printf("\n--- Yeni Ogrenci Ekleme ---\n");
    kullanicidan_veri_al_ozel("Ogrenci Adi", yeni_ogrenci->ogrenci_ad, MAX_AD_SOYAD_UZUNLUK);
    kullanicidan_veri_al_ozel("Ogrenci Soyadi", yeni_ogrenci->ogrenci_soyad, MAX_AD_SOYAD_UZUNLUK);
    if (strlen(yeni_ogrenci->ogrenci_ad) == 0 || strlen(yeni_ogrenci->ogrenci_soyad) == 0) {
        printf("Hata: Ad/Soyad bos. Iptal.\n"); free(yeni_ogrenci); return liste_basi;
    }
    char temp_ogr_no[MAX_OGRENCI_NO_UZUNLUK];
    benzersiz_ogrenci_no_uret(liste_basi, temp_ogr_no);
    string_kopyala_guvenli(yeni_ogrenci->ogrenci_numarasi, temp_ogr_no, MAX_OGRENCI_NO_UZUNLUK);
    printf("Otomatik Atanan Ogrenci No: %s\n", yeni_ogrenci->ogrenci_numarasi);
    yeni_ogrenci->kutuphane_puani = 100;
    yeni_ogrenci->son_islem_zamani_ms = (long long)time(NULL) * 1000;
    yeni_ogrenci->sonraki_ogrenci = NULL; yeni_ogrenci->onceki_ogrenci = NULL;
    if (liste_basi == NULL) {
        liste_basi = yeni_ogrenci; *liste_sonu_adresi = yeni_ogrenci;
    } else {
        (*liste_sonu_adresi)->sonraki_ogrenci = yeni_ogrenci;
        yeni_ogrenci->onceki_ogrenci = *liste_sonu_adresi;
        *liste_sonu_adresi = yeni_ogrenci;
    }
    printf("Ogrenci '%s %s' (No: %s, Puan: %d) eklendi.\n",
           yeni_ogrenci->ogrenci_ad, yeni_ogrenci->ogrenci_soyad, yeni_ogrenci->ogrenci_numarasi, yeni_ogrenci->kutuphane_puani);
    ogrencileri_bellekten_diske_yaz(OGRENCILER_DOSYASI, liste_basi);
    return liste_basi;
}

void tum_ogrencileri_goster(ogrenci_bilgisi *liste_basi) {
    printf("\n--- Kayitli Tum Ogrenciler ---\n");
    if (!liste_basi) { printf("Sistemde kayitli ogrenci yok.\n"); return; }
    printf("----------------------------------------------------------------------------\n");
    printf("| Ogrenci No | Adı Soyadı                     | Kütüphane Puanı |\n");
    printf("----------------------------------------------------------------------------\n");
    char ad_soyad_tampon[MAX_AD_SOYAD_UZUNLUK * 2 + 2];
    for (ogrenci_bilgisi *g = liste_basi; g != NULL; g = g->sonraki_ogrenci) {
        snprintf(ad_soyad_tampon, sizeof(ad_soyad_tampon), "%s %s", g->ogrenci_ad, g->ogrenci_soyad);
        printf("| %-10s | %-30.30s | %-15d |\n", g->ogrenci_numarasi, ad_soyad_tampon, g->kutuphane_puani);
    }
    printf("----------------------------------------------------------------------------\n");
}

ogrenci_bilgisi* ogrenci_ara_numara_ile(ogrenci_bilgisi *liste_basi, const char* ogr_no) {
    for (ogrenci_bilgisi *g = liste_basi; g != NULL; g = g->sonraki_ogrenci) {
        if (string_karsilastir_manuel(g->ogrenci_numarasi, ogr_no, 1) == 0) return g;
    }
    return NULL;
}

ogrenci_bilgisi* ogrenci_sil_fonksiyonu(ogrenci_bilgisi *liste_basi, ogrenci_bilgisi **liste_sonu_adresi, odunc_kayit_bilgisi *odunc_listesi, kitap_bilgisi* kitap_listesi_basi) {
    printf("\n--- Ogrenci Silme ---\n");
    if (!liste_basi) { printf("Silinecek ogrenci yok.\n"); return NULL; }
    tum_ogrencileri_goster(liste_basi);
    char silinecek_no_str[MAX_OGRENCI_NO_UZUNLUK];
    kullanicidan_veri_al_ozel("Silmek istediginiz Ogrenci Numarasi (0: Iptal)", silinecek_no_str, MAX_OGRENCI_NO_UZUNLUK);
    if (string_karsilastir_manuel(silinecek_no_str, "0", 1) == 0) { printf("Iptal.\n"); return liste_basi; }
    int odunc_kitap_var = 0;
    for(kitap_bilgisi* k_iter = kitap_listesi_basi; k_iter != NULL; k_iter = k_iter->sonraki_kitap) {
        for(kitap_kopyasi_bilgisi* kopya_iter = k_iter->kopyalarin_listesi; kopya_iter != NULL; kopya_iter = kopya_iter->sonraki_kopya) {
            if(string_karsilastir_manuel(kopya_iter->durum, silinecek_no_str, 1) == 0) {
                odunc_kitap_var = 1;
                printf("UYARI: Ogrencinin odunc kitabi var (Etiket: %s).\n", kopya_iter->etiket_numarasi); break;
            }
        } if(odunc_kitap_var) break;
    }
    if(odunc_kitap_var) {
        char onay[5]; kullanicidan_veri_al_ozel("Yine de sil? (e/h)", onay, 5);
        if(!(onay[0] == 'e' || onay[0] == 'E')) { printf("Iptal.\n"); return liste_basi; }
        printf("DIKKAT: Odunc kitaplar manuel 'RAFTA' yapilmali!\n");
    }
    ogrenci_bilgisi *gecici = liste_basi, *silinecek_ogrenci = NULL;
    while (gecici != NULL) {
        if (string_karsilastir_manuel(gecici->ogrenci_numarasi, silinecek_no_str, 1) == 0) { silinecek_ogrenci = gecici; break; }
        gecici = gecici->sonraki_ogrenci;
    }
    if (!silinecek_ogrenci) { printf("Hata: '%s' no'lu ogrenci yok.\n", silinecek_no_str); return liste_basi; }
    if (silinecek_ogrenci == liste_basi) {
        liste_basi = silinecek_ogrenci->sonraki_ogrenci;
        if (liste_basi) liste_basi->onceki_ogrenci = NULL; else *liste_sonu_adresi = NULL;
    } else if (silinecek_ogrenci == *liste_sonu_adresi) {
        *liste_sonu_adresi = silinecek_ogrenci->onceki_ogrenci; (*liste_sonu_adresi)->sonraki_ogrenci = NULL;
    } else {
        silinecek_ogrenci->onceki_ogrenci->sonraki_ogrenci = silinecek_ogrenci->sonraki_ogrenci;
        silinecek_ogrenci->sonraki_ogrenci->onceki_ogrenci = silinecek_ogrenci->onceki_ogrenci;
    }
    printf("Ogrenci '%s %s' (No: %s) silindi.\n", silinecek_ogrenci->ogrenci_ad, silinecek_ogrenci->ogrenci_soyad, silinecek_ogrenci->ogrenci_numarasi);
    free(silinecek_ogrenci);
    ogrencileri_bellekten_diske_yaz(OGRENCILER_DOSYASI, liste_basi);
    return liste_basi;
}

ogrenci_bilgisi* ogrenci_guncelle_fonksiyonu(ogrenci_bilgisi *liste_basi) {
    printf("\n--- Ogrenci Guncelleme ---\n");
    if (!liste_basi) { printf("Guncellenecek ogrenci yok.\n"); return NULL; }
    tum_ogrencileri_goster(liste_basi);
    char guncellenecek_no_str[MAX_OGRENCI_NO_UZUNLUK];
    kullanicidan_veri_al_ozel("Guncellenecek Ogrenci No (0: Iptal)", guncellenecek_no_str, MAX_OGRENCI_NO_UZUNLUK);
    if (string_karsilastir_manuel(guncellenecek_no_str, "0", 1) == 0) { printf("Iptal.\n"); return liste_basi; }
    ogrenci_bilgisi *bulunan_ogrenci = ogrenci_ara_numara_ile(liste_basi, guncellenecek_no_str);
    if (!bulunan_ogrenci) { printf("Hata: '%s' no'lu ogrenci yok.\n", guncellenecek_no_str); return liste_basi; }
    printf("Ogrenci '%s %s' (No: %s, Puan: %d) bilgileri (ENTER: Degistirme):\n",
           bulunan_ogrenci->ogrenci_ad, bulunan_ogrenci->ogrenci_soyad, bulunan_ogrenci->ogrenci_numarasi, bulunan_ogrenci->kutuphane_puani);
    char tampon[MAX_AD_SOYAD_UZUNLUK], puan_tampon[10];
    kullanicidan_veri_al_ozel("Yeni Ad", tampon, MAX_AD_SOYAD_UZUNLUK);
    if (strlen(tampon) > 0) string_kopyala_guvenli(bulunan_ogrenci->ogrenci_ad, tampon, MAX_AD_SOYAD_UZUNLUK);
    kullanicidan_veri_al_ozel("Yeni Soyad", tampon, MAX_AD_SOYAD_UZUNLUK);
    if (strlen(tampon) > 0) string_kopyala_guvenli(bulunan_ogrenci->ogrenci_soyad, tampon, MAX_AD_SOYAD_UZUNLUK);
    printf("Yeni Kutuphane Puani (Mevcut: %d): ", bulunan_ogrenci->kutuphane_puani);
    kullanicidan_veri_al_ozel("", puan_tampon, 10);
    if (strlen(puan_tampon) > 0) {
        int gecerli_puan_mi = 1, k = (puan_tampon[0] == '-' ? 1:0);
        for(; puan_tampon[k] != '\0'; ++k) if(!isdigit(puan_tampon[k])) { gecerli_puan_mi = 0; break; }
        if(gecerli_puan_mi) bulunan_ogrenci->kutuphane_puani = atoi(puan_tampon);
        else printf("Gecersiz puan, degistirilmedi.\n");
    }
    printf("Ogrenci (No: %s) guncellendi.\n", bulunan_ogrenci->ogrenci_numarasi);
    ogrencileri_bellekten_diske_yaz(OGRENCILER_DOSYASI, liste_basi);
    return liste_basi;
}

void tum_ogrencileri_bellekten_sil(ogrenci_bilgisi **liste_basi_adresi, ogrenci_bilgisi **liste_sonu_adresi) {
    ogrenci_bilgisi *silinecek;
    while (*liste_basi_adresi != NULL) {
        silinecek = *liste_basi_adresi; *liste_basi_adresi = (*liste_basi_adresi)->sonraki_ogrenci; free(silinecek);
    }
    *liste_sonu_adresi = NULL;
}

void kitap_kopyalarini_bellekten_sil(kitap_kopyasi_bilgisi **kopya_liste_basi_adresi) {
    kitap_kopyasi_bilgisi *silinecek;
    while (*kopya_liste_basi_adresi != NULL) {
        silinecek = *kopya_liste_basi_adresi;
        *kopya_liste_basi_adresi = (*kopya_liste_basi_adresi)->sonraki_kopya; free(silinecek);
    }
}

void tum_kitaplari_bellekten_sil(kitap_bilgisi **liste_basi_adresi) {
    kitap_bilgisi *silinecek_kitap;
    while (*liste_basi_adresi != NULL) {
        silinecek_kitap = *liste_basi_adresi; *liste_basi_adresi = (*liste_basi_adresi)->sonraki_kitap;
        kitap_kopyalarini_bellekten_sil(&(silinecek_kitap->kopyalarin_listesi)); free(silinecek_kitap);
    }
}

void kitabi_sirali_ekle(kitap_bilgisi **liste_basi_adresi, kitap_bilgisi *yeni_kitap) {
    if (yeni_kitap == NULL) return; yeni_kitap->sonraki_kitap = NULL;
    if (*liste_basi_adresi == NULL) { *liste_basi_adresi = yeni_kitap; return; }
    kitap_bilgisi *gezici = *liste_basi_adresi, *onceki = NULL;
    while (gezici != NULL) {
        int ad_k = string_karsilastir_manuel(yeni_kitap->kitap_ad, gezici->kitap_ad, 0);
        if (ad_k < 0) break;
        else if (ad_k == 0) {
            int isbn_k = string_karsilastir_manuel(yeni_kitap->isbn_numarasi, gezici->isbn_numarasi, 1);
            if (isbn_k < 0) break;
            else if (isbn_k == 0) {
                 fprintf(stderr, "UYARI: '%s'-'%s' kitap zaten var.\n", yeni_kitap->kitap_ad, yeni_kitap->isbn_numarasi);
                 return;
            }
        }
        onceki = gezici; gezici = gezici->sonraki_kitap;
    }
    if (onceki == NULL) { yeni_kitap->sonraki_kitap = *liste_basi_adresi; *liste_basi_adresi = yeni_kitap; }
    else { yeni_kitap->sonraki_kitap = onceki->sonraki_kitap; onceki->sonraki_kitap = yeni_kitap; }
}

kitap_bilgisi* kitaplari_diskten_bellege_al(const char *ana_dosya_adi, const char *kopya_dosya_adi) {
    kitap_bilgisi *ana_kitap_listesi_basi = NULL;
    FILE *ana_dosya = fopen(ana_dosya_adi, "r");
    if (!ana_dosya) {
        printf("DEBUG: '%s' ana kitap dosyasi ACILAMADI veya BULUNAMADI.\n", ana_dosya_adi);
        return NULL;
    }
    printf("DEBUG: '%s' dosyasindan ana kitap bilgileri okunmaya baslaniyor...\n", ana_dosya_adi);
    char satir[MAX_SATIR_UZUNLUK];
    int satir_no_ana = 0;
    while (fgets(satir, sizeof(satir), ana_dosya)) {
        satir_no_ana++;
        satir_sonu_karakterlerini_temizle_ozel(satir);
        if (strlen(satir) < 5) continue;
        kitap_bilgisi *yeni_ana_kitap = (kitap_bilgisi*)calloc(1, sizeof(kitap_bilgisi));
        if (!yeni_ana_kitap) {
            fprintf(stderr, "HATA: Ana kitap icin bellek ayrılamadı (satir %d)!\n", satir_no_ana);
            continue;
        }
        char *isbn_str = strtok(satir, ",");
        char *ad_str = strtok(NULL, ",");
        char *adet_str_dosyadan = strtok(NULL, "\n"); // Dosyadaki adet, kopyalarla teyit edilecek

        if (isbn_str && ad_str && adet_str_dosyadan) {
            string_kopyala_guvenli(yeni_ana_kitap->isbn_numarasi, isbn_str, MAX_ISBN_UZUNLUK);
            string_kopyala_guvenli(yeni_ana_kitap->kitap_ad, ad_str, MAX_KITAP_ADI_UZUNLUK);
            string_kopyala_guvenli(yeni_ana_kitap->dil_kodu, (rand()%2 ? "tr-TR" : "en-US"), 6);
            yeni_ana_kitap->kopyalarin_listesi = NULL;
            yeni_ana_kitap->kopya_adedi = 0; // Kopyalar okundukca artacak
            yeni_ana_kitap->sonraki_kitap = NULL;
            kitabi_sirali_ekle(&ana_kitap_listesi_basi, yeni_ana_kitap);
        } else {
            fprintf(stderr, "UYARI: '%s' dosyasinda %d. satir hatali formatta, atlandi.\n", ana_dosya_adi, satir_no_ana);
            free(yeni_ana_kitap);
        }
    }
    fclose(ana_dosya);
    printf("DEBUG: '%s' dosyasindan ana kitap bilgileri okunmasi tamamlandi.\n", ana_dosya_adi);

    FILE *kopya_dosya = fopen(kopya_dosya_adi, "r");
    if (!kopya_dosya) {
        printf("DEBUG: '%s' kitap kopyalari dosyasi ACILAMADI veya BULUNAMADI.\n", kopya_dosya_adi);
        for(kitap_bilgisi* k_iter = ana_kitap_listesi_basi; k_iter != NULL; k_iter = k_iter->sonraki_kitap) {
            k_iter->kopya_adedi = 0;
        }
        return ana_kitap_listesi_basi;
    }

    printf("DEBUG: '%s' dosyasindan kitap kopyalari okunmaya baslaniyor...\n", kopya_dosya_adi);
    int satir_no_kopya = 0;
    char satir_orj[MAX_SATIR_UZUNLUK];

    while (fgets(satir, sizeof(satir), kopya_dosya)) {
        satir_no_kopya++;
        string_kopyala_guvenli(satir_orj, satir, MAX_SATIR_UZUNLUK);
        satir_sonu_karakterlerini_temizle_ozel(satir_orj);

        printf("\nDEBUG KOPYA_SATIR %d (ORJ): [%s]\n", satir_no_kopya, satir_orj);

        satir_sonu_karakterlerini_temizle_ozel(satir);
        if (strlen(satir) < 7) {
            printf("DEBUG KOPYA_SATIR %d: Cok kisa, atlandi.\n", satir_no_kopya);
            continue;
        }

        kitap_kopyasi_bilgisi *yeni_kopya = (kitap_kopyasi_bilgisi*)calloc(1, sizeof(kitap_kopyasi_bilgisi));
        if (!yeni_kopya) {
            fprintf(stderr, "HATA: Kitap kopyasi icin bellek ayrılamadı (satir %d)!\n", satir_no_kopya);
            continue;
        }

        char *etiket_str = strtok(satir, ",");
        char *ana_isbn_str = strtok(NULL, ",");
        char *durum_str = strtok(NULL, "\n");

        printf("DEBUG KOPYA_SATIR %d PARCALAR:\n", satir_no_kopya);
        printf("   ETIKET_STR: [%s]\n", etiket_str ? etiket_str : "NULL (strtok basarisiz)");
        printf("   ANA_ISBN_STR: [%s]\n", ana_isbn_str ? ana_isbn_str : "NULL (strtok basarisiz)");
        printf("   DURUM_STR: [%s]\n", durum_str ? durum_str : "NULL (strtok basarisiz)");

        if (etiket_str && ana_isbn_str && durum_str) {
            string_kopyala_guvenli(yeni_kopya->etiket_numarasi, etiket_str, MAX_ETIKET_NO_UZUNLUK);
            string_kopyala_guvenli(yeni_kopya->durum, durum_str, MAX_DURUM_UZUNLUK);
            const char* gunler[] = {"Pzt", "Sal", "Car", "Per", "Cum", "Cmt", "Paz"};
            string_kopyala_guvenli(yeni_kopya->eklendigi_gun, gunler[rand()%7], 3);
            yeni_kopya->sonraki_kopya = NULL;

            kitap_bilgisi *ait_oldugu_kitap = NULL;
            printf("   ANA_ISBN_STR (Kopyadan): [%s] icin ana kitap aranıyor...\n", ana_isbn_str);
            for (kitap_bilgisi *k_iter = ana_kitap_listesi_basi; k_iter != NULL; k_iter = k_iter->sonraki_kitap) {
                printf("      Karsilastiriliyor: [Kopya ISBN: %s] vs [Ana Kitap Listesi ISBN: %s]\n", ana_isbn_str, k_iter->isbn_numarasi);
                if (string_karsilastir_manuel(k_iter->isbn_numarasi, ana_isbn_str, 1) == 0) {
                    ait_oldugu_kitap = k_iter;
                    printf("         ESLESME BULUNDU! Ana Kitap: %s (ISBN: %s)\n", k_iter->kitap_ad, k_iter->isbn_numarasi);
                    break;
                }
            }

            if (ait_oldugu_kitap) {
                if (ait_oldugu_kitap->kopyalarin_listesi == NULL) {
                    ait_oldugu_kitap->kopyalarin_listesi = yeni_kopya;
                } else {
                    kitap_kopyasi_bilgisi *kopya_gezici = ait_oldugu_kitap->kopyalarin_listesi;
                    while (kopya_gezici->sonraki_kopya != NULL) {
                        kopya_gezici = kopya_gezici->sonraki_kopya;
                    }
                    kopya_gezici->sonraki_kopya = yeni_kopya;
                }
                ait_oldugu_kitap->kopya_adedi++;
                printf("   KOPYA '%s' basariyla '%s' kitabina eklendi. Yeni kopya adedi: %d\n",
                       yeni_kopya->etiket_numarasi, ait_oldugu_kitap->kitap_ad, ait_oldugu_kitap->kopya_adedi);
            } else {
                fprintf(stderr, "UYARI (DEBUG): KOPYA_SATIR %d - '%s' ISBN'li ana kitap bulunamadi. Kopya (Etiket: %s) atlandi.\n",
                        satir_no_kopya, ana_isbn_str ? ana_isbn_str : "BILINMEYEN_ISBN", etiket_str ? etiket_str : "BILINMEYEN_ETIKET");
                free(yeni_kopya);
            }
        } else {
            fprintf(stderr, "UYARI (DEBUG): KOPYA_SATIR %d - Satir parcalanamadi (strtok hatasi), atlandi. Orjinal: [%s]\n",
                    satir_no_kopya, satir_orj);
            free(yeni_kopya);
        }
    }
    fclose(kopya_dosya);
    printf("DEBUG: '%s' dosyasindan kitap kopyalari okunmasi tamamlandi.\n", kopya_dosya_adi);
    return ana_kitap_listesi_basi;
}

void kitaplari_bellekten_diske_yaz(const char *ana_dosya_adi, const char *kopya_dosya_adi, kitap_bilgisi *liste_basi) {
    FILE *ana_dosya = fopen(ana_dosya_adi, "w");
    if (!ana_dosya) { fprintf(stderr, "KRITIK HATA: '%s' acilamadi!\n", ana_dosya_adi); return; }
    for (kitap_bilgisi *k_iter = liste_basi; k_iter != NULL; k_iter = k_iter->sonraki_kitap) {
        fprintf(ana_dosya, "%s,%s,%d\n", k_iter->isbn_numarasi, k_iter->kitap_ad, k_iter->kopya_adedi);
    } fclose(ana_dosya);
    FILE *kopya_dosya = fopen(kopya_dosya_adi, "w");
    if (!kopya_dosya) { fprintf(stderr, "KRITIK HATA: '%s' acilamadi!\n", kopya_dosya_adi); return; }
    for (kitap_bilgisi *k_iter = liste_basi; k_iter != NULL; k_iter = k_iter->sonraki_kitap) {
        for (kitap_kopyasi_bilgisi *kopya_iter = k_iter->kopyalarin_listesi; kopya_iter != NULL; kopya_iter = kopya_iter->sonraki_kopya) {
            fprintf(kopya_dosya, "%s,%s,%s\n", kopya_iter->etiket_numarasi, k_iter->isbn_numarasi, kopya_iter->durum);
        }
    } fclose(kopya_dosya);
}

kitap_bilgisi* kitap_ara_isbn_ile(kitap_bilgisi* liste_basi, const char* isbn) {
    for(kitap_bilgisi* k_iter = liste_basi; k_iter != NULL; k_iter = k_iter->sonraki_kitap) {
        if(string_karsilastir_manuel(k_iter->isbn_numarasi, isbn, 1) == 0) return k_iter;
    } return NULL;
}

kitap_bilgisi* kitap_ekle_fonksiyonu(kitap_bilgisi *liste_basi) {
    printf("\n--- Yeni Kitap Ekleme ---\n");
    kitap_bilgisi *yeni_kitap = (kitap_bilgisi*)calloc(1, sizeof(kitap_bilgisi));
    if (!yeni_kitap) { fprintf(stderr, "Hata: Kitap bellek!\n"); return liste_basi; }
    kullanicidan_veri_al_ozel("Kitap Adi", yeni_kitap->kitap_ad, MAX_KITAP_ADI_UZUNLUK);
    kullanicidan_veri_al_ozel("Kitap ISBN (13 Hane)", yeni_kitap->isbn_numarasi, MAX_ISBN_UZUNLUK);
    int adet = kullanicidan_sayi_al_ozel("Kac adet kopya (min 1)");
    if (strlen(yeni_kitap->kitap_ad) == 0 || strlen(yeni_kitap->isbn_numarasi) != 13 || adet <= 0) {
        printf("Hata: Ad bos, ISBN!=13 veya adet<=0. Iptal.\n"); free(yeni_kitap); return liste_basi;
    }
    if (kitap_ara_isbn_ile(liste_basi, yeni_kitap->isbn_numarasi) != NULL) {
         printf("Hata: '%s' ISBN'li kitap zaten var. Iptal.\n", yeni_kitap->isbn_numarasi); free(yeni_kitap); return liste_basi;
    }
    string_kopyala_guvenli(yeni_kitap->dil_kodu, "tr-TR", 6);
    for (int i = 0; i < adet; ++i) {
        kitap_kopyasi_bilgisi *yeni_kopya = (kitap_kopyasi_bilgisi*)calloc(1, sizeof(kitap_kopyasi_bilgisi));
        if (!yeni_kopya) { fprintf(stderr, "Hata: Kopya %d bellek! Atlandi.\n", i + 1); continue; }
        char etiket_no_tampon[MAX_ETIKET_NO_UZUNLUK];
        snprintf(etiket_no_tampon, MAX_ETIKET_NO_UZUNLUK, "%s_%d", yeni_kitap->isbn_numarasi, i+1);
        string_kopyala_guvenli(yeni_kopya->etiket_numarasi, etiket_no_tampon, MAX_ETIKET_NO_UZUNLUK);
        string_kopyala_guvenli(yeni_kopya->durum, "RAFTA", MAX_DURUM_UZUNLUK);
        const char* gunler_k[] = {"Pzt", "Sal", "Car", "Per", "Cum", "Cmt", "Paz"};
        string_kopyala_guvenli(yeni_kopya->eklendigi_gun, gunler_k[rand()%7], 3);
        if (yeni_kitap->kopyalarin_listesi == NULL) yeni_kitap->kopyalarin_listesi = yeni_kopya;
        else {
            kitap_kopyasi_bilgisi *k_g = yeni_kitap->kopyalarin_listesi;
            while (k_g->sonraki_kopya != NULL) k_g = k_g->sonraki_kopya;
            k_g->sonraki_kopya = yeni_kopya;
        }
        yeni_kitap->kopya_adedi++;
    }
    if (yeni_kitap->kopya_adedi == 0) {
        printf("Hata: Hic kopya olusturulamadi. Iptal.\n"); free(yeni_kitap); return liste_basi;
    }
    kitabi_sirali_ekle(&liste_basi, yeni_kitap);
    printf("Kitap '%s' (ISBN: %s) %d kopya ile eklendi.\n", yeni_kitap->kitap_ad, yeni_kitap->isbn_numarasi, yeni_kitap->kopya_adedi);
    kitaplari_bellekten_diske_yaz(KITAPLAR_ANA_DOSYASI, KITAP_KOPYALARI_DOSYASI, liste_basi);
    return liste_basi;
}

void tum_kitaplari_goster(kitap_bilgisi *liste_basi) {
    printf("\n--- Kayitli Tum Kitaplar (Ana Bilgiler) ---\n");
    if (!liste_basi) { printf("Sistemde kayitli kitap yok.\n"); return; }
    printf("-------------------------------------------------------------------------------------\n");
    printf("| ISBN          | Kitap Adı                                  | Kopya Adedi |\n");
    printf("-------------------------------------------------------------------------------------\n");
    for (kitap_bilgisi *k = liste_basi; k != NULL; k = k->sonraki_kitap) {
        printf("| %-13s | %-42.42s | %-11d |\n", k->isbn_numarasi, k->kitap_ad, k->kopya_adedi);
    }
    printf("-------------------------------------------------------------------------------------\n");
}

void kitap_yazar_listesinden_kitap_sil(kitap_yazar_eslesmesi **dizi_basi, int *dizi_boyutu, const char* silinecek_isbn);

kitap_bilgisi* kitap_sil_fonksiyonu(kitap_bilgisi *liste_basi, kitap_yazar_eslesmesi **kitap_yazar_dizisi_ptr, int *kitap_yazar_sayisi_ptr) {
    printf("\n--- Kitap Silme ---\n");
    if (!liste_basi) { printf("Silinecek kitap yok.\n"); return NULL; }
    tum_kitaplari_goster(liste_basi);
    char silinecek_isbn[MAX_ISBN_UZUNLUK];
    kullanicidan_veri_al_ozel("Silinecek Kitap ISBN (0: Iptal)", silinecek_isbn, MAX_ISBN_UZUNLUK);
    if (string_karsilastir_manuel(silinecek_isbn, "0", 1) == 0) { printf("Iptal.\n"); return liste_basi; }
    kitap_bilgisi* kontrol_kitap = kitap_ara_isbn_ile(liste_basi, silinecek_isbn);
    if(kontrol_kitap) {
        for(kitap_kopyasi_bilgisi* kopya_iter = kontrol_kitap->kopyalarin_listesi; kopya_iter != NULL; kopya_iter = kopya_iter->sonraki_kopya) {
            if(string_karsilastir_manuel(kopya_iter->durum, "RAFTA", 1) != 0) {
                printf("UYARI: Odunc verilmis kopya var (Etiket: %s, Durum: %s).\n", kopya_iter->etiket_numarasi, kopya_iter->durum);
                char onay[5]; kullanicidan_veri_al_ozel("Yine de sil? (e/h)", onay, 5);
                if(!(onay[0] == 'e' || onay[0] == 'E')) { printf("Iptal.\n"); return liste_basi; }
                printf("DIKKAT: Odunc durumu manuel takip edilmeli!\n"); break;
            }
        }
    }
    kitap_bilgisi *gecici = liste_basi, *onceki = NULL; int bulundu = 0;
    while (gecici != NULL) {
        if (string_karsilastir_manuel(gecici->isbn_numarasi, silinecek_isbn, 1) == 0) { bulundu = 1; break; }
        onceki = gecici; gecici = gecici->sonraki_kitap;
    }
    if (!bulundu) { printf("Hata: '%s' ISBN'li kitap yok.\n", silinecek_isbn); return liste_basi; }
    if (onceki == NULL) liste_basi = gecici->sonraki_kitap; else onceki->sonraki_kitap = gecici->sonraki_kitap;
    printf("Kitap '%s' (ISBN: %s) ve kopyalari silindi.\n", gecici->kitap_ad, gecici->isbn_numarasi);
    kitap_kopyalarini_bellekten_sil(&(gecici->kopyalarin_listesi)); free(gecici);
    kitap_yazar_listesinden_kitap_sil(kitap_yazar_dizisi_ptr, kitap_yazar_sayisi_ptr, silinecek_isbn);
    kitaplari_bellekten_diske_yaz(KITAPLAR_ANA_DOSYASI, KITAP_KOPYALARI_DOSYASI, liste_basi);
    return liste_basi;
}

kitap_bilgisi* kitap_guncelle_fonksiyonu(kitap_bilgisi *liste_basi) {
    printf("\n--- Kitap Guncelleme ---\n");
    if (!liste_basi) { printf("Guncellenecek kitap yok.\n"); return NULL; }
    tum_kitaplari_goster(liste_basi);
    char guncellenecek_isbn[MAX_ISBN_UZUNLUK];
    kullanicidan_veri_al_ozel("Guncellenecek Kitap ISBN (0: Iptal)", guncellenecek_isbn, MAX_ISBN_UZUNLUK);
    if (string_karsilastir_manuel(guncellenecek_isbn, "0", 1) == 0) { printf("Iptal.\n"); return liste_basi; }
    kitap_bilgisi *bulunan_kitap = kitap_ara_isbn_ile(liste_basi, guncellenecek_isbn);
    if (!bulunan_kitap) { printf("Hata: '%s' ISBN'li kitap yok.\n", guncellenecek_isbn); return liste_basi; }
    printf("Kitap '%s' (ISBN: %s) bilgileri (ENTER: Degistirme):\n", bulunan_kitap->kitap_ad, bulunan_kitap->isbn_numarasi);
    char tampon_ad[MAX_KITAP_ADI_UZUNLUK];
    kullanicidan_veri_al_ozel("Yeni Kitap Adi", tampon_ad, MAX_KITAP_ADI_UZUNLUK);
    if (strlen(tampon_ad) > 0) {
        kitap_bilgisi *onceki = NULL, *gezici_cikar = liste_basi;
        while(gezici_cikar != NULL && gezici_cikar != bulunan_kitap) { onceki = gezici_cikar; gezici_cikar = gezici_cikar->sonraki_kitap; }
        if (gezici_cikar == bulunan_kitap) {
            if(onceki == NULL) liste_basi = bulunan_kitap->sonraki_kitap; else onceki->sonraki_kitap = bulunan_kitap->sonraki_kitap;
            string_kopyala_guvenli(bulunan_kitap->kitap_ad, tampon_ad, MAX_KITAP_ADI_UZUNLUK);
            bulunan_kitap->sonraki_kitap = NULL;
            kitabi_sirali_ekle(&liste_basi, bulunan_kitap);
            printf("Kitap adi guncellendi ve liste siralandi.\n");
        } else printf("Kitap listede bulunurken hata, ad guncellenemedi.\n");
    } else printf("Kitap adi degistirilmedi.\n");
    printf("Mevcut Kopya Adedi: %d\n", bulunan_kitap->kopya_adedi);
    int yeni_adet = kullanicidan_sayi_al_ozel("Yeni kopya adedi (-1: Degistirme, min 0)");
    if(yeni_adet != -1 && yeni_adet >=0) {
        if (yeni_adet > bulunan_kitap->kopya_adedi) {
            int eklenecek_sayi = yeni_adet - bulunan_kitap->kopya_adedi;
            printf("%d yeni kopya eklenecek...\n", eklenecek_sayi);
            int son_kopya_no = 0;
             for(kitap_kopyasi_bilgisi* k_iter = bulunan_kitap->kopyalarin_listesi; k_iter != NULL; k_iter = k_iter->sonraki_kopya) {
                const char* alt_cizgi_sonrasi = strrchr(k_iter->etiket_numarasi, '_');
                if(alt_cizgi_sonrasi && alt_cizgi_sonrasi[1] != '\0') {
                    int no = atoi(alt_cizgi_sonrasi + 1); if (no > son_kopya_no) son_kopya_no = no;
                }
            }
            for(int i=0; i<eklenecek_sayi; ++i) {
                kitap_kopyasi_bilgisi *y_e_k = (kitap_kopyasi_bilgisi*)calloc(1, sizeof(kitap_kopyasi_bilgisi));
                if(!y_e_k) {fprintf(stderr, "Ek kopya bellek hatasi!\n"); break;}
                son_kopya_no++; char etiket_t[MAX_ETIKET_NO_UZUNLUK];
                snprintf(etiket_t, MAX_ETIKET_NO_UZUNLUK, "%s_%d", bulunan_kitap->isbn_numarasi, son_kopya_no);
                string_kopyala_guvenli(y_e_k->etiket_numarasi, etiket_t, MAX_ETIKET_NO_UZUNLUK);
                string_kopyala_guvenli(y_e_k->durum, "RAFTA", MAX_DURUM_UZUNLUK);
                 if (bulunan_kitap->kopyalarin_listesi == NULL) bulunan_kitap->kopyalarin_listesi = y_e_k;
                else {
                    kitap_kopyasi_bilgisi *k_g = bulunan_kitap->kopyalarin_listesi;
                    while (k_g->sonraki_kopya != NULL) k_g = k_g->sonraki_kopya; k_g->sonraki_kopya = y_e_k;
                } bulunan_kitap->kopya_adedi++;
            }
        } else if (yeni_adet < bulunan_kitap->kopya_adedi) {
            int silinecek_sayi = bulunan_kitap->kopya_adedi - yeni_adet;
            printf("%d kopya silinecek (rafta olanlar oncelikli)...\n", silinecek_sayi);
            for(int i=0; i < silinecek_sayi; ++i) {
                kitap_kopyasi_bilgisi *s_k_g = bulunan_kitap->kopyalarin_listesi, *s_k_o = NULL, *s_a = NULL, *s_a_o = NULL;
                while(s_k_g != NULL) {
                    if(string_karsilastir_manuel(s_k_g->durum, "RAFTA", 1) == 0) { s_a = s_k_g; s_a_o = s_k_o; }
                    s_k_o = s_k_g; s_k_g = s_k_g->sonraki_kopya;
                }
                if(s_a) {
                    printf("Kopya '%s' siliniyor...\n", s_a->etiket_numarasi);
                    if(s_a_o == NULL) bulunan_kitap->kopyalarin_listesi = s_a->sonraki_kopya; else s_a_o->sonraki_kopya = s_a->sonraki_kopya;
                    free(s_a); bulunan_kitap->kopya_adedi--;
                } else { printf("Silinecek uygun kopya yok. %d adet silinemedi.\n", silinecek_sayi - i); break; }
            }
        }
        printf("Kopya adedi %d olarak guncellendi.\n", bulunan_kitap->kopya_adedi);
    }
    printf("Kitap (ISBN: %s) guncellendi.\n", bulunan_kitap->isbn_numarasi);
    kitaplari_bellekten_diske_yaz(KITAPLAR_ANA_DOSYASI, KITAP_KOPYALARI_DOSYASI, liste_basi);
    return liste_basi;
}

kitap_yazar_eslesmesi* kitap_yazar_iliskilerini_diskten_bellege_al(const char *dosya_adi, int *okunan_sayi) {
    *okunan_sayi = 0; FILE *dosya = fopen(dosya_adi, "r");
    if (!dosya) { printf("Bilgi: '%s' bulunamadi.\n", dosya_adi); return NULL; }
    int satir_sayisi_gecici = 0; char gecici_satir[MAX_SATIR_UZUNLUK];
    while(fgets(gecici_satir, sizeof(gecici_satir), dosya)) {
        satir_sonu_karakterlerini_temizle_ozel(gecici_satir); if(strlen(gecici_satir) > 5) satir_sayisi_gecici++;
    } rewind(dosya);
    if (satir_sayisi_gecici == 0) { printf("'%s' bos.\n", dosya_adi); fclose(dosya); return NULL; }
    kitap_yazar_eslesmesi *dizi = (kitap_yazar_eslesmesi*)malloc(satir_sayisi_gecici * sizeof(kitap_yazar_eslesmesi));
    if (!dizi) { fprintf(stderr, "HATA: KY iliski bellek!\n"); fclose(dosya); return NULL; }
    char satir_buf[MAX_SATIR_UZUNLUK]; int index = 0;
    while (fgets(satir_buf, sizeof(satir_buf), dosya) && index < satir_sayisi_gecici) {
        satir_sonu_karakterlerini_temizle_ozel(satir_buf); if (strlen(satir_buf) < 5) continue;
        char *isbn_str = strtok(satir_buf, ","); char *yazarid_str = strtok(NULL, "\n");
        if (isbn_str && yazarid_str) {
            string_kopyala_guvenli(dizi[index].kitap_isbn_no, isbn_str, MAX_ISBN_UZUNLUK);
            dizi[index].yazar_kimlik_id = atoi(yazarid_str);
            dizi[index].iliski_onceligi = (short)(rand()%10 + 1);
            index++;
        }
    } fclose(dosya); *okunan_sayi = index;
    printf("'%s' dosyasindan %d KY iliskisi okundu.\n", dosya_adi, *okunan_sayi);
    if (index < satir_sayisi_gecici && index > 0) {
        kitap_yazar_eslesmesi *y_d_b = (kitap_yazar_eslesmesi*)realloc(dizi, index * sizeof(kitap_yazar_eslesmesi));
        if (y_d_b) dizi = y_d_b;
    } else if (index == 0 && satir_sayisi_gecici > 0) { free(dizi); dizi = NULL; *okunan_sayi = 0; }
    return dizi;
}

void kitap_yazar_iliskilerini_bellekten_diske_yaz(const char *dosya_adi, kitap_yazar_eslesmesi *dizi, int eleman_sayisi) {
    FILE *dosya = fopen(dosya_adi, "w");
    if (!dosya) { fprintf(stderr, "KRITIK HATA: '%s' acilamadi!\n", dosya_adi); return; }
    for (int i = 0; i < eleman_sayisi; ++i) {
        fprintf(dosya, "%s,%d\n", dizi[i].kitap_isbn_no, dizi[i].yazar_kimlik_id);
    } fclose(dosya);
}

void kitap_yazar_listesinde_yazar_id_guncelle(kitap_yazar_eslesmesi **dizi_basi_ptr, int *dizi_boyutu_ptr, int silinen_yazar_id) {
    if (!dizi_basi_ptr || !(*dizi_basi_ptr) || !dizi_boyutu_ptr || *dizi_boyutu_ptr == 0) return;
    int guncellenen_kayit_sayisi = 0;
    for (int i = 0; i < *dizi_boyutu_ptr; ++i) {
        if ((*dizi_basi_ptr)[i].yazar_kimlik_id == silinen_yazar_id) {
            (*dizi_basi_ptr)[i].yazar_kimlik_id = -1; guncellenen_kayit_sayisi++;
        }
    }
    if (guncellenen_kayit_sayisi > 0) {
        printf("%d ID'li yazar silindi, %d KY eslesmesi guncellendi (Yazar ID: -1).\n", silinen_yazar_id, guncellenen_kayit_sayisi);
        kitap_yazar_iliskilerini_bellekten_diske_yaz(KITAP_YAZAR_DOSYASI, *dizi_basi_ptr, *dizi_boyutu_ptr);
    }
}

void kitap_yazar_listesinden_kitap_sil(kitap_yazar_eslesmesi **dizi_basi_ptr, int *dizi_boyutu_ptr, const char* silinecek_isbn) {
    if (!dizi_basi_ptr || !(*dizi_basi_ptr) || !dizi_boyutu_ptr || *dizi_boyutu_ptr == 0) return;
    int yeni_boyut = 0;
    kitap_yazar_eslesmesi *yeni_dizi = (kitap_yazar_eslesmesi*)malloc(*dizi_boyutu_ptr * sizeof(kitap_yazar_eslesmesi));
    if (!yeni_dizi) { fprintf(stderr, "Hata: KY silme bellek!\n"); return; }
    for (int i = 0; i < *dizi_boyutu_ptr; ++i) {
        if (string_karsilastir_manuel((*dizi_basi_ptr)[i].kitap_isbn_no, silinecek_isbn, 1) != 0) {
            yeni_dizi[yeni_boyut++] = (*dizi_basi_ptr)[i];
        }
    }
    if (yeni_boyut < *dizi_boyutu_ptr) {
        printf("'%s' ISBN'li kitap silindi, %d KY eslesmesi kaldirildi.\n", silinecek_isbn, *dizi_boyutu_ptr - yeni_boyut);
        free(*dizi_basi_ptr);
        if (yeni_boyut > 0) {
            *dizi_basi_ptr = (kitap_yazar_eslesmesi*)realloc(yeni_dizi, yeni_boyut * sizeof(kitap_yazar_eslesmesi));
             if(!(*dizi_basi_ptr)) *dizi_basi_ptr = yeni_dizi;
        } else { *dizi_basi_ptr = NULL; free(yeni_dizi); }
        *dizi_boyutu_ptr = yeni_boyut;
        kitap_yazar_iliskilerini_bellekten_diske_yaz(KITAP_YAZAR_DOSYASI, *dizi_basi_ptr, *dizi_boyutu_ptr);
    } else free(yeni_dizi);
}

void kitap_yazar_eslestir_fonksiyonu(kitap_yazar_eslesmesi **dizi_basi_ptr, int *dizi_boyutu_ptr, kitap_bilgisi *kitap_listesi, yazar_bilgisi *yazar_listesi) {
    printf("\n--- Kitap - Yazar Eslestirme ---\n");
    char isbn_giris[MAX_ISBN_UZUNLUK];
    kullanicidan_veri_al_ozel("Eslestirilecek Kitap ISBN", isbn_giris, MAX_ISBN_UZUNLUK);
    kitap_bilgisi *b_k = kitap_ara_isbn_ile(kitap_listesi, isbn_giris);
    if (!b_k) { printf("Hata: '%s' ISBN'li kitap yok.\n", isbn_giris); return; }
    int yazar_id_giris = kullanicidan_sayi_al_ozel("Eslestirilecek Yazar ID");
    yazar_bilgisi *b_y = NULL;
    for (yazar_bilgisi *y_i = yazar_listesi; y_i != NULL; y_i = y_i->sonraki_yazar) if (y_i->yazar_id == yazar_id_giris) { b_y = y_i; break; }
    if (!b_y) { printf("Hata: %d ID'li yazar yok.\n", yazar_id_giris); return; }
    for(int i=0; i < *dizi_boyutu_ptr; ++i) {
        if (string_karsilastir_manuel((*dizi_basi_ptr)[i].kitap_isbn_no, isbn_giris, 1) == 0 && (*dizi_basi_ptr)[i].yazar_kimlik_id == yazar_id_giris) {
            printf("Bu kitap/yazar zaten eslesik.\n"); return;
        }
    }
    kitap_yazar_eslesmesi *y_d = (kitap_yazar_eslesmesi*)realloc(*dizi_basi_ptr, (*dizi_boyutu_ptr + 1) * sizeof(kitap_yazar_eslesmesi));
    if (!y_d) { fprintf(stderr, "HATA: KY eslesme bellek!\n"); return; }
    *dizi_basi_ptr = y_d;
    string_kopyala_guvenli((*dizi_basi_ptr)[*dizi_boyutu_ptr].kitap_isbn_no, isbn_giris, MAX_ISBN_UZUNLUK);
    (*dizi_basi_ptr)[*dizi_boyutu_ptr].yazar_kimlik_id = yazar_id_giris;
    (*dizi_basi_ptr)[*dizi_boyutu_ptr].iliski_onceligi = (short)(*dizi_boyutu_ptr + 1);
    (*dizi_boyutu_ptr)++;
    printf("Kitap '%s' (ISBN: %s) ile Yazar '%s %s' (ID: %d) eslestirildi.\n", b_k->kitap_ad, isbn_giris, b_y->yazar_ad, b_y->yazar_soyad, yazar_id_giris);
    kitap_yazar_iliskilerini_bellekten_diske_yaz(KITAP_YAZAR_DOSYASI, *dizi_basi_ptr, *dizi_boyutu_ptr);
}

void kitabinyazarini_guncelle_fonksiyonu(kitap_yazar_eslesmesi **dizi_basi_ptr, int *dizi_boyutu_ptr, kitap_bilgisi *kitap_listesi, yazar_bilgisi *yazar_listesi) {
    printf("\n--- Kitabin Yazarini Guncelleme ---\n");
    char isbn_giris[MAX_ISBN_UZUNLUK];
    kullanicidan_veri_al_ozel("Yazari guncellenecek Kitap ISBN", isbn_giris, MAX_ISBN_UZUNLUK);
    kitap_bilgisi *b_k = kitap_ara_isbn_ile(kitap_listesi, isbn_giris);
    if (!b_k) { printf("Hata: '%s' ISBN'li kitap yok.\n", isbn_giris); return; }
    printf("Kitap: %s\nMevcut Yazarlari:\n", b_k->kitap_ad); int m_y_s = 0;
    for(int i=0; i < *dizi_boyutu_ptr; ++i) {
        if(string_karsilastir_manuel((*dizi_basi_ptr)[i].kitap_isbn_no, isbn_giris, 1)==0 && (*dizi_basi_ptr)[i].yazar_kimlik_id != -1) {
            char y_a_s_t[MAX_AD_SOYAD_UZUNLUK * 2] = "Bilinmiyor";
            for(yazar_bilgisi* y_i = yazar_listesi; y_i != NULL; y_i = y_i->sonraki_yazar) if(y_i->yazar_id == (*dizi_basi_ptr)[i].yazar_kimlik_id) {
                snprintf(y_a_s_t, sizeof(y_a_s_t), "%s %s (ID: %d)", y_i->yazar_ad, y_i->yazar_soyad, y_i->yazar_id); break;
            } printf(" - %s\n", y_a_s_t); m_y_s++;
        }
    } if (m_y_s == 0) printf(" (Aktif yazar yok)\n");
    printf("Bu kitabin yazarlarini yeniden tanimla.\nOnce mevcutlar silinecek, sonra yeniler eklenecek.\n");
    char onay_g[5]; kullanicidan_veri_al_ozel("Devam? (e/h)", onay_g, 5);
    if (!(onay_g[0] == 'e' || onay_g[0] == 'E')) { printf("Iptal.\n"); return; }
    kitap_yazar_eslesmesi *g_y_d = (kitap_yazar_eslesmesi*)malloc(*dizi_boyutu_ptr * sizeof(kitap_yazar_eslesmesi));
    if(!g_y_d) {fprintf(stderr,"Bellek hatasi!\n"); return;} int g_y_d_b = 0;
    for (int i = 0; i < *dizi_boyutu_ptr; ++i) {
        if (string_karsilastir_manuel((*dizi_basi_ptr)[i].kitap_isbn_no, isbn_giris, 1) != 0 || (*dizi_basi_ptr)[i].yazar_kimlik_id == -1) {
            g_y_d[g_y_d_b++] = (*dizi_basi_ptr)[i];
        }
    } free(*dizi_basi_ptr); *dizi_basi_ptr = g_y_d; *dizi_boyutu_ptr = g_y_d_b;
    printf("Yeni yazarlari ekleyin (Yazar ID 0: Bitir):\n"); tum_yazarlari_goster(yazar_listesi);
    while(1) {
        int yeni_yazar_id = kullanicidan_sayi_al_ozel("Yeni Yazar ID (0: Bitir)"); if (yeni_yazar_id == 0) break;
        yazar_bilgisi *y_b_y = NULL;
        for (yazar_bilgisi *y_i = yazar_listesi; y_i != NULL; y_i = y_i->sonraki_yazar) if (y_i->yazar_id == yeni_yazar_id) { y_b_y = y_i; break; }
        if (!y_b_y) { printf("Hata: %d ID'li yazar yok.\n", yeni_yazar_id); continue; }
        kitap_yazar_eslesmesi *g_d = (kitap_yazar_eslesmesi*)realloc(*dizi_basi_ptr, (*dizi_boyutu_ptr + 1) * sizeof(kitap_yazar_eslesmesi));
        if (!g_d) { fprintf(stderr, "HATA: Yeni KY bellek!\n"); break; }
        *dizi_basi_ptr = g_d;
        string_kopyala_guvenli((*dizi_basi_ptr)[*dizi_boyutu_ptr].kitap_isbn_no, isbn_giris, MAX_ISBN_UZUNLUK);
        (*dizi_basi_ptr)[*dizi_boyutu_ptr].yazar_kimlik_id = yeni_yazar_id;
        (*dizi_basi_ptr)[*dizi_boyutu_ptr].iliski_onceligi = (short)(*dizi_boyutu_ptr + 1);
        (*dizi_boyutu_ptr)++;
        printf("Yazar '%s %s' (ID: %d) eklendi.\n", y_b_y->yazar_ad, y_b_y->yazar_soyad, yeni_yazar_id);
    }
    printf("Kitabin yazarlari guncellendi.\n");
    kitap_yazar_iliskilerini_bellekten_diske_yaz(KITAP_YAZAR_DOSYASI, *dizi_basi_ptr, *dizi_boyutu_ptr);
}

void tum_kitap_yazar_iliskilerini_bellekten_sil(kitap_yazar_eslesmesi **dizi_basi_ptr, int *dizi_boyutu_ptr) {
    if (dizi_basi_ptr && *dizi_basi_ptr) { free(*dizi_basi_ptr); *dizi_basi_ptr = NULL; } *dizi_boyutu_ptr = 0;
}

odunc_kayit_bilgisi* odunc_kayitlarini_diskten_bellege_al(const char* dosya_adi) {
    odunc_kayit_bilgisi *liste_basi = NULL, *liste_sonu = NULL;
    FILE *dosya = fopen(dosya_adi, "r");
    if (!dosya) { printf("Bilgi: '%s' bulunamadi.\n", dosya_adi); return NULL; }
    char satir[MAX_SATIR_UZUNLUK]; int satir_no = 0;
    while(fgets(satir, sizeof(satir), dosya)) {
        satir_no++; satir_sonu_karakterlerini_temizle_ozel(satir); if(strlen(satir) < 10) continue;
        odunc_kayit_bilgisi *yeni_kayit = (odunc_kayit_bilgisi*)calloc(1, sizeof(odunc_kayit_bilgisi));
        if(!yeni_kayit) { fprintf(stderr, "Hata: Odunc bellek (satir %d)!\n", satir_no); continue; }
        char *ogr_no_str=strtok(satir,","); char *etiket_str=strtok(NULL,",");
        char *tur_str=strtok(NULL,","); char *tarih_str=strtok(NULL,"\n");
        if(ogr_no_str && etiket_str && tur_str && tarih_str) {
            string_kopyala_guvenli(yeni_kayit->ogrenci_no_islem, ogr_no_str, MAX_OGRENCI_NO_UZUNLUK);
            string_kopyala_guvenli(yeni_kayit->kitap_etiket_no_islem, etiket_str, MAX_ETIKET_NO_UZUNLUK);
            yeni_kayit->islem_turu_kodu = atoi(tur_str);
            string_kopyala_guvenli(yeni_kayit->islem_tarihi_str, tarih_str, 11);
            snprintf(yeni_kayit->islem_yapan_terminal_id, 10, "T%02dLOAD", rand()%5+1);
            if (liste_basi == NULL) { liste_basi = yeni_kayit; liste_sonu = yeni_kayit; }
            else { liste_sonu->sonraki_islem_kaydi = yeni_kayit; liste_sonu = yeni_kayit; }
        } else { fprintf(stderr, "UYARI: '%s' %d. satir hatali.\n", dosya_adi, satir_no); free(yeni_kayit); }
    } fclose(dosya); printf("'%s' okundu.\n", dosya_adi); return liste_basi;
}

void odunc_kayitlarini_bellekten_diske_yaz(const char* dosya_adi, odunc_kayit_bilgisi *liste_basi) {
    FILE *dosya = fopen(dosya_adi, "w");
    if(!dosya) { fprintf(stderr, "KRITIK HATA: '%s' acilamadi!\n", dosya_adi); return; }
    for(odunc_kayit_bilgisi *g = liste_basi; g != NULL; g = g->sonraki_islem_kaydi) {
        fprintf(dosya, "%s,%s,%d,%s\n", g->ogrenci_no_islem, g->kitap_etiket_no_islem, g->islem_turu_kodu, g->islem_tarihi_str);
    } fclose(dosya);
}

void tum_odunc_kayitlarini_bellekten_sil(odunc_kayit_bilgisi **liste_basi_adresi) {
    odunc_kayit_bilgisi *silinecek;
    while(*liste_basi_adresi != NULL) {
        silinecek = *liste_basi_adresi; *liste_basi_adresi = (*liste_basi_adresi)->sonraki_islem_kaydi; free(silinecek);
    }
}

odunc_kayit_bilgisi* yeni_odunc_islemi_ekle(odunc_kayit_bilgisi* liste_basi, const char* ogr_no, const char* etiket_no, int islem_turu, const char* tarih) {
    odunc_kayit_bilgisi *y_k = (odunc_kayit_bilgisi*)calloc(1, sizeof(odunc_kayit_bilgisi));
    if(!y_k) { fprintf(stderr, "Hata: Yeni odunc bellek!\n"); return liste_basi; }
    string_kopyala_guvenli(y_k->ogrenci_no_islem, ogr_no, MAX_OGRENCI_NO_UZUNLUK);
    string_kopyala_guvenli(y_k->kitap_etiket_no_islem, etiket_no, MAX_ETIKET_NO_UZUNLUK);
    y_k->islem_turu_kodu = islem_turu; string_kopyala_guvenli(y_k->islem_tarihi_str, tarih, 11);
    snprintf(y_k->islem_yapan_terminal_id, 10, "TERM%02d", rand()%10);
    if(liste_basi == NULL) liste_basi = y_k;
    else {
        odunc_kayit_bilgisi *g = liste_basi; while(g->sonraki_islem_kaydi != NULL) g = g->sonraki_islem_kaydi; g->sonraki_islem_kaydi = y_k;
    }
    odunc_kayitlarini_bellekten_diske_yaz(ODUNC_ISLEMLERI_DOSYASI, liste_basi); return liste_basi;
}

void kitap_odunc_al_teslim_et_arayuzu(ogrenci_bilgisi *ogrenci_listesi, kitap_bilgisi *kitap_listesi, odunc_kayit_bilgisi **odunc_listesi_ptr) {
    printf("\n--- Kitap Odunc Al / Teslim Et ---\n");
    char ogr_no_g[MAX_OGRENCI_NO_UZUNLUK]; kullanicidan_veri_al_ozel("Ogrenci No", ogr_no_g, MAX_OGRENCI_NO_UZUNLUK);
    ogrenci_bilgisi *i_y_o = ogrenci_ara_numara_ile(ogrenci_listesi, ogr_no_g);
    if (!i_y_o) { printf("Hata: '%s' no'lu ogrenci yok.\n", ogr_no_g); return; }
    char etiket_no_g[MAX_ETIKET_NO_UZUNLUK]; kullanicidan_veri_al_ozel("Kitap Etiket No", etiket_no_g, MAX_ETIKET_NO_UZUNLUK);
    kitap_bilgisi *a_k = NULL; kitap_kopyasi_bilgisi *i_y_kopya = NULL;
    for (kitap_bilgisi *k_i = kitap_listesi; k_i != NULL; k_i = k_i->sonraki_kitap) {
        for (kitap_kopyasi_bilgisi *kopya_i = k_i->kopyalarin_listesi; kopya_i != NULL; kopya_i = kopya_i->sonraki_kopya) {
            if (string_karsilastir_manuel(kopya_i->etiket_numarasi, etiket_no_g, 1) == 0) { a_k = k_i; i_y_kopya = kopya_i; break; }
        } if (i_y_kopya) break;
    }
    if (!i_y_kopya || !a_k) { printf("Hata: '%s' etiketli kopya yok.\n", etiket_no_g); return; }
    printf("Ogrenci: %s %s (Puan: %d)\nKitap: %s (Etiket: %s, Durum: %s)\n",
           i_y_o->ogrenci_ad, i_y_o->ogrenci_soyad, i_y_o->kutuphane_puani, a_k->kitap_ad, i_y_kopya->etiket_numarasi, i_y_kopya->durum);
    int islem_s = kullanicidan_sayi_al_ozel("Islem (0: Odunc Al, 1: Teslim Et, 9: Iptal)");
    char bugun_t[11]; guncel_tarihi_al_string(bugun_t, sizeof(bugun_t));
    if (islem_s == 0) {
        if (i_y_o->kutuphane_puani < 0) { printf("Hata: Ogrenci puani (%d) negatif.\n", i_y_o->kutuphane_puani); return; }
        if (string_karsilastir_manuel(i_y_kopya->durum, "RAFTA", 1) != 0) { printf("Hata: Kopya ('%s') RAFTA degil. Durum: %s\n", i_y_kopya->etiket_numarasi, i_y_kopya->durum); return; }
        int tum_kopyalar_oduncte = 1;
        for(kitap_kopyasi_bilgisi* k_iter_check = a_k->kopyalarin_listesi; k_iter_check != NULL; k_iter_check = k_iter_check->sonraki_kopya) {
            if(string_karsilastir_manuel(k_iter_check->durum, "RAFTA", 1) == 0) { tum_kopyalar_oduncte = 0; break; }
        }
        if(tum_kopyalar_oduncte && a_k->kopya_adedi > 0 && string_karsilastir_manuel(i_y_kopya->durum, "RAFTA", 1) != 0) {
             printf("Islem Basarisiz: Bu kitabin (%s) RAFTA kopyasi kalmamis.\n", a_k->kitap_ad);
             return;
        }
        string_kopyala_guvenli(i_y_kopya->durum, i_y_o->ogrenci_numarasi, MAX_DURUM_UZUNLUK);
        *odunc_listesi_ptr = yeni_odunc_islemi_ekle(*odunc_listesi_ptr, i_y_o->ogrenci_numarasi, i_y_kopya->etiket_numarasi, 0, bugun_t);
        kitaplari_bellekten_diske_yaz(KITAPLAR_ANA_DOSYASI, KITAP_KOPYALARI_DOSYASI, kitap_listesi);
        printf("Kitap '%s' (Etiket: %s), ogrenci '%s' tarafindan %s'de odunc alindi.\n", a_k->kitap_ad, i_y_kopya->etiket_numarasi, i_y_o->ogrenci_numarasi, bugun_t);
    } else if (islem_s == 1) {
        if (string_karsilastir_manuel(i_y_kopya->durum, i_y_o->ogrenci_numarasi, 1) != 0) {
            printf("Hata: Kopya ('%s') bu ogrenci (%s) tarafindan alinmamis. Durum: %s\n", i_y_kopya->etiket_numarasi, i_y_o->ogrenci_numarasi, i_y_kopya->durum); return;
        }
        char alis_t_str[11] = ""; odunc_kayit_bilgisi *s_a_k = NULL;
        for(odunc_kayit_bilgisi *o_i = *odunc_listesi_ptr; o_i != NULL; o_i = o_i->sonraki_islem_kaydi) {
            if(string_karsilastir_manuel(o_i->ogrenci_no_islem, i_y_o->ogrenci_numarasi, 1) == 0 &&
               string_karsilastir_manuel(o_i->kitap_etiket_no_islem, i_y_kopya->etiket_numarasi, 1) == 0 && o_i->islem_turu_kodu == 0) s_a_k = o_i;
        }
        if(s_a_k) string_kopyala_guvenli(alis_t_str, s_a_k->islem_tarihi_str, 11);
        else printf("UYARI: Alis tarihi bulunamadi! Ceza hesaplanamayacak.\n");
        string_kopyala_guvenli(i_y_kopya->durum, "RAFTA", MAX_DURUM_UZUNLUK);
        *odunc_listesi_ptr = yeni_odunc_islemi_ekle(*odunc_listesi_ptr, i_y_o->ogrenci_numarasi, i_y_kopya->etiket_numarasi, 1, bugun_t);
        kitaplari_bellekten_diske_yaz(KITAPLAR_ANA_DOSYASI, KITAP_KOPYALARI_DOSYASI, kitap_listesi);
        printf("Kitap '%s' (Etiket: %s), ogrenci '%s' tarafindan %s'de teslim edildi.\n", a_k->kitap_ad, i_y_kopya->etiket_numarasi, i_y_o->ogrenci_numarasi, bugun_t);
        if (strlen(alis_t_str) == 10) {
            struct tm tm_a, tm_t;
            if (tarih_string_to_tm(alis_t_str, &tm_a) && tarih_string_to_tm(bugun_t, &tm_t)) {
                double g_f = gun_farki_hesapla(tm_a, tm_t);
                if (g_f > 15.0001) {
                    i_y_o->kutuphane_puani -= 10;
                    printf("BILGI: Kitap 15 gunden sonra teslim (%.0f gun). -10 ceza. Yeni puan: %d\n", g_f, i_y_o->kutuphane_puani);
                    ogrencileri_bellekten_diske_yaz(OGRENCILER_DOSYASI, ogrenci_listesi);
                }
            } else printf("UYARI: Tarih cevirme hatasi, ceza hesaplanamadi.\n");
        }
    } else if (islem_s == 9) printf("Iptal.\n"); else printf("Gecersiz islem.\n");
}

void ogrenci_bilgisi_goruntule(ogrenci_bilgisi *ogrenci_listesi, odunc_kayit_bilgisi *odunc_listesi) {
    printf("\n--- Ogrenci Bilgisi Goruntuleme ---\n");
    char ogr_no_g[MAX_OGRENCI_NO_UZUNLUK]; kullanicidan_veri_al_ozel("Ogrenci No", ogr_no_g, MAX_OGRENCI_NO_UZUNLUK);
    ogrenci_bilgisi *b_o = ogrenci_ara_numara_ile(ogrenci_listesi, ogr_no_g);
    if (!b_o) { printf("Hata: '%s' no'lu ogrenci yok.\n", ogr_no_g); return; }
    printf("\nOgrenci Kisisel Bilgileri:\n---------------------------\nOgrenci No : %s\nAd Soyad   : %s %s\nPuan       : %d\n---------------------------\n",
           b_o->ogrenci_numarasi, b_o->ogrenci_ad, b_o->ogrenci_soyad, b_o->kutuphane_puani);
    printf("\nOgrencinin Kitap Hareketleri:\n------------------------------------------------------------------\n| Etiket No         | Islem Turu | Tarih      |\n------------------------------------------------------------------\n");
    int h_s = 0;
    for (odunc_kayit_bilgisi *o_i = odunc_listesi; o_i != NULL; o_i = o_i->sonraki_islem_kaydi) {
        if (string_karsilastir_manuel(o_i->ogrenci_no_islem, b_o->ogrenci_numarasi, 1) == 0) {
            printf("| %-17.17s | %-10s | %-10s |\n", o_i->kitap_etiket_no_islem, (o_i->islem_turu_kodu == 0 ? "Odunc Alma" : "Teslim Etme"), o_i->islem_tarihi_str);
            h_s++;
        }
    } if (h_s == 0) printf("| Bu ogrenciye ait hareket yok.                                |\n");
    printf("------------------------------------------------------------------\n");
}

void kitap_teslim_etmemis_ogrencileri_listele(kitap_bilgisi *kitap_listesi, ogrenci_bilgisi *ogrenci_listesi) {
    printf("\n--- Kitap Teslim Etmemis Ogrenciler ---\n");
    printf("---------------------------------------------------------------------------------------------\n");
    printf("| Ogrenci No | Ogrenci Ad Soyad             | Kitap Etiket No     | Kitap Adi                  |\n");
    printf("---------------------------------------------------------------------------------------------\n");
    int sayac = 0;
    for (kitap_bilgisi *k_i = kitap_listesi; k_i != NULL; k_i = k_i->sonraki_kitap) {
        for (kitap_kopyasi_bilgisi *kopya_i = k_i->kopyalarin_listesi; kopya_i != NULL; kopya_i = kopya_i->sonraki_kopya) {
            if (string_karsilastir_manuel(kopya_i->durum, "RAFTA", 1) != 0) {
                ogrenci_bilgisi *o_a_o = ogrenci_ara_numara_ile(ogrenci_listesi, kopya_i->durum);
                char o_a_s[MAX_AD_SOYAD_UZUNLUK*2] = "Bilinmiyor";
                if(o_a_o) snprintf(o_a_s, sizeof(o_a_s), "%s %s", o_a_o->ogrenci_ad, o_a_o->ogrenci_soyad);
                printf("| %-10s | %-28.28s | %-19.19s | %-26.26s |\n", kopya_i->durum, o_a_s, kopya_i->etiket_numarasi, k_i->kitap_ad);
                sayac++;
            }
        }
    } if (sayac == 0) printf("| Teslim edilmemis kitap yok.                                                               |\n");
    printf("---------------------------------------------------------------------------------------------\n");
}

void cezali_ogrencileri_listele(ogrenci_bilgisi *ogrenci_listesi) {
    printf("\n--- Cezali Ogrenciler (Puani < 0) ---\n");
    printf("----------------------------------------------------------\n");
    printf("| Ogrenci No | Adı Soyadı                     | Puanı    |\n");
    printf("----------------------------------------------------------\n");
    int sayac = 0;
    for (ogrenci_bilgisi *o_i = ogrenci_listesi; o_i != NULL; o_i = o_i->sonraki_ogrenci) {
        if (o_i->kutuphane_puani < 0) {
             char a_s_t[MAX_AD_SOYAD_UZUNLUK*2+2]; snprintf(a_s_t, sizeof(a_s_t), "%s %s", o_i->ogrenci_ad, o_i->ogrenci_soyad);
             printf("| %-10s | %-30.30s | %-8d |\n", o_i->ogrenci_numarasi, a_s_t, o_i->kutuphane_puani); sayac++;
        }
    } if (sayac == 0) printf("| Cezali ogrenci yok.                                      |\n");
    printf("----------------------------------------------------------\n");
}

void kitap_bilgisi_goruntule_menu(kitap_bilgisi *kitap_listesi) {
    printf("\n--- Kitap Bilgisi Goruntuleme ---\n");
    char k_a_g[MAX_KITAP_ADI_UZUNLUK]; kullanicidan_veri_al_ozel("Kitap Adi (veya parcasi)", k_a_g, MAX_KITAP_ADI_UZUNLUK);
    int b_k_s = 0; char k_a_g_kucuk[MAX_KITAP_ADI_UZUNLUK]; string_kopyala_guvenli(k_a_g_kucuk, k_a_g, MAX_KITAP_ADI_UZUNLUK); stringi_kucuk_harfe_cevir_manuel(k_a_g_kucuk);
    for (kitap_bilgisi *k_i = kitap_listesi; k_i != NULL; k_i = k_i->sonraki_kitap) {
        char k_i_ad_k[MAX_KITAP_ADI_UZUNLUK]; string_kopyala_guvenli(k_i_ad_k, k_i->kitap_ad, MAX_KITAP_ADI_UZUNLUK); stringi_kucuk_harfe_cevir_manuel(k_i_ad_k);
        if (strstr(k_i_ad_k, k_a_g_kucuk) != NULL) {
            b_k_s++;
            printf("\nKitap Bilgileri:\n-------------------------------------------------\nAdı        : %s\nISBN       : %s\nKopya Adedi: %d\n-------------------------------------------------\n",
                   k_i->kitap_ad, k_i->isbn_numarasi, k_i->kopya_adedi);
            printf("Kopyalarin Durumu:\n-----------------------------------\n| Etiket No         | Durumu      |\n-----------------------------------\n");
            if (k_i->kopyalarin_listesi) {
                for (kitap_kopyasi_bilgisi *kopya_i = k_i->kopyalarin_listesi; kopya_i != NULL; kopya_i = kopya_i->sonraki_kopya) {
                    printf("| %-17.17s | %-11.11s |\n", kopya_i->etiket_numarasi, kopya_i->durum);
                }
            } else printf("| Kopya yok.                         |\n");
            printf("-----------------------------------\n");
        }
    } if (b_k_s == 0) printf("'%s' adinda kitap bulunamadi.\n", k_a_g);
}

void raftaki_kitaplari_listele(kitap_bilgisi *kitap_listesi) {
    printf("\n--- Raftaki Kitaplar ---\n");
    printf("---------------------------------------------------------------------------------------------\n");
    printf("| Etiket No         | Kitap Adi                                  | ISBN          |\n");
    printf("---------------------------------------------------------------------------------------------\n");
    int sayac = 0;
    for (kitap_bilgisi *k_i = kitap_listesi; k_i != NULL; k_i = k_i->sonraki_kitap) {
        for (kitap_kopyasi_bilgisi *kopya_i = k_i->kopyalarin_listesi; kopya_i != NULL; kopya_i = kopya_i->sonraki_kopya) {
            if (string_karsilastir_manuel(kopya_i->durum, "RAFTA", 1) == 0) {
                 printf("| %-17.17s | %-42.42s | %-13s |\n", kopya_i->etiket_numarasi, k_i->kitap_ad, k_i->isbn_numarasi); sayac++;
            }
        }
    } if (sayac == 0) printf("| Rafta kitap kopyasi yok.                                                                  |\n");
    printf("---------------------------------------------------------------------------------------------\n");
}

void zamaninda_teslim_edilmeyen_kitaplari_listele(odunc_kayit_bilgisi *odunc_listesi, kitap_bilgisi* kitap_listesi, ogrenci_bilgisi* ogrenci_listesi) {
    printf("\n--- Zamaninda Teslim Edilmeyen Kitaplar (15 Gunu Gecmis ve Halen Oduncte) ---\n");
    printf("------------------------------------------------------------------------------------------------------------------\n");
    printf("| Ogrenci No | Ogrenci Ad Soyad      | Etiket No         | Kitap Adi                | Alis Tarihi | Geciken Gun |\n");
    printf("------------------------------------------------------------------------------------------------------------------\n");
    int sayac = 0; char b_t_s[11]; guncel_tarihi_al_string(b_t_s, sizeof(b_t_s)); struct tm tm_b;
    if (!tarih_string_to_tm(b_t_s, &tm_b)) { printf("Hata: Guncel tarih alinamadi.\n"); return; }
    for (kitap_bilgisi *k_i = kitap_listesi; k_i != NULL; k_i = k_i->sonraki_kitap) {
        for (kitap_kopyasi_bilgisi *kopya_i = k_i->kopyalarin_listesi; kopya_i != NULL; kopya_i = kopya_i->sonraki_kopya) {
            if (string_karsilastir_manuel(kopya_i->durum, "RAFTA", 1) != 0) {
                char *o_a_o_n = kopya_i->durum, *o_k_e = kopya_i->etiket_numarasi, alis_t[11] = "";
                odunc_kayit_bilgisi* s_a = NULL;
                for(odunc_kayit_bilgisi* o_k = odunc_listesi; o_k != NULL; o_k = o_k->sonraki_islem_kaydi) {
                    if(o_k->islem_turu_kodu == 0 && string_karsilastir_manuel(o_k->ogrenci_no_islem, o_a_o_n, 1) == 0 &&
                       string_karsilastir_manuel(o_k->kitap_etiket_no_islem, o_k_e, 1) == 0) s_a = o_k;
                }
                int teslim_edildi_mi = 0; if(s_a) {
                    for(odunc_kayit_bilgisi* o_k_t = s_a->sonraki_islem_kaydi; o_k_t != NULL; o_k_t = o_k_t->sonraki_islem_kaydi) {
                         if(o_k_t->islem_turu_kodu == 1 && string_karsilastir_manuel(o_k_t->ogrenci_no_islem, o_a_o_n, 1) == 0 &&
                           string_karsilastir_manuel(o_k_t->kitap_etiket_no_islem, o_k_e, 1) == 0) { teslim_edildi_mi = 1; break; }
                    }
                }
                if (s_a && !teslim_edildi_mi) {
                    string_kopyala_guvenli(alis_t, s_a->islem_tarihi_str, 11); struct tm tm_a;
                    if (tarih_string_to_tm(alis_t, &tm_a)) {
                        double g_f = gun_farki_hesapla(tm_a, tm_b);
                        if (g_f > 15.0001) {
                            ogrenci_bilgisi *ogr = ogrenci_ara_numara_ile(ogrenci_listesi, o_a_o_n);
                            char o_a_s[MAX_AD_SOYAD_UZUNLUK*2] = "Bilinmiyor"; if(ogr) snprintf(o_a_s, sizeof(o_a_s), "%s %s", ogr->ogrenci_ad, ogr->ogrenci_soyad);
                            printf("| %-10s | %-21.21s | %-17.17s | %-24.24s | %-11s | %-11.0f |\n", o_a_o_n, o_a_s, o_k_e, k_i->kitap_ad, alis_t, g_f); sayac++;
                        }
                    }
                }
            }
        }
    } if (sayac == 0) printf("| Zamaninda teslim edilmemis kitap yok.                                                                           |\n");
    printf("------------------------------------------------------------------------------------------------------------------\n");
}

void yazar_bilgisi_goruntule_menu(yazar_bilgisi *yazar_listesi, kitap_bilgisi *kitap_listesi, kitap_yazar_eslesmesi *ky_dizisi, int ky_dizi_boyutu) {
    printf("\n--- Yazar Bilgisi Goruntuleme ---\n");
    char y_a_g[MAX_AD_SOYAD_UZUNLUK]; kullanicidan_veri_al_ozel("Yazar Adi (veya parcasi)", y_a_g, MAX_AD_SOYAD_UZUNLUK);
    int b_y_s = 0; char y_a_g_k[MAX_AD_SOYAD_UZUNLUK]; string_kopyala_guvenli(y_a_g_k, y_a_g, MAX_AD_SOYAD_UZUNLUK); stringi_kucuk_harfe_cevir_manuel(y_a_g_k);
    for (yazar_bilgisi *y_i = yazar_listesi; y_i != NULL; y_i = y_i->sonraki_yazar) {
        char y_t_a[MAX_AD_SOYAD_UZUNLUK*2], y_t_a_k[MAX_AD_SOYAD_UZUNLUK*2];
        snprintf(y_t_a, sizeof(y_t_a), "%s %s", y_i->yazar_ad, y_i->yazar_soyad);
        string_kopyala_guvenli(y_t_a_k, y_t_a, sizeof(y_t_a_k)); stringi_kucuk_harfe_cevir_manuel(y_t_a_k);
        if (strstr(y_t_a_k, y_a_g_k) != NULL) {
            b_y_s++;
            printf("\nYazar Bilgileri:\n-------------------------------------------------\nID         : %d\nAd Soyad   : %s %s\n-------------------------------------------------\n", y_i->yazar_id, y_i->yazar_ad, y_i->yazar_soyad);
            printf("Bu Yazara Ait Kitaplar:\n---------------------------------------------------------------------\n| ISBN          | Kitap Adi                                  |\n---------------------------------------------------------------------\n");
            int y_k_s = 0;
            for(int i=0; i < ky_dizi_boyutu; ++i) {
                if (ky_dizisi[i].yazar_kimlik_id == y_i->yazar_id) {
                    kitap_bilgisi *kitap = kitap_ara_isbn_ile(kitap_listesi, ky_dizisi[i].kitap_isbn_no);
                    if(kitap) { printf("| %-13s | %-42.42s |\n", kitap->isbn_numarasi, kitap->kitap_ad); y_k_s++; }
                }
            } if (y_k_s == 0) printf("| Bu yazara ait kitap yok.                                          |\n");
            printf("---------------------------------------------------------------------\n");
        }
    } if (b_y_s == 0) printf("'%s' adinda yazar bulunamadi.\n", y_a_g);
}

void yazar_ekle_yonlendirici_ana(yazar_bilgisi **liste_basi_ptr, kitap_yazar_eslesmesi** d, int* s);
void yazar_sil_yonlendirici_ana(yazar_bilgisi **liste_basi_ptr, kitap_yazar_eslesmesi **dizi_ptr, int *dizi_boyut_ptr);
void yazar_guncelle_yonlendirici_ana(yazar_bilgisi **liste_basi_ptr, kitap_yazar_eslesmesi** d, int* s);
void yazar_listele_yonlendirici_ana(yazar_bilgisi **liste_basi_ptr, kitap_yazar_eslesmesi** d, int* s);
void yazar_bilgi_goruntule_yonlendirici_ana(yazar_bilgisi **liste_basi_ptr, kitap_bilgisi **kitap_listesi_ptr, kitap_yazar_eslesmesi **ky_dizi_ptr, int *ky_dizi_boyut_ptr);
void ogrenci_ekle_yonlendirici_ana(ogrenci_bilgisi **liste_basi_ptr, ogrenci_bilgisi **liste_sonu_ptr);
void ogrenci_sil_yonlendirici_ana(ogrenci_bilgisi **liste_basi_ptr, ogrenci_bilgisi **liste_sonu_ptr, odunc_kayit_bilgisi **odunc_ptr, kitap_bilgisi **kitap_ptr);
void ogrenci_guncelle_yonlendirici_ana(ogrenci_bilgisi **liste_basi_ptr);
void ogrenci_bilgi_goruntule_yonlendirici_menu(ogrenci_bilgisi **liste_basi_ptr, odunc_kayit_bilgisi **odunc_ptr);
void kitap_teslim_etmemis_ogrencileri_yonlendirici_menu(kitap_bilgisi **kitap_ptr, ogrenci_bilgisi **ogr_bas_ptr);
void cezali_ogrencileri_yonlendirici_menu(ogrenci_bilgisi **liste_basi_ptr);
void tum_ogrencileri_listele_yonlendirici_menu(ogrenci_bilgisi **liste_basi_ptr);
void kitap_odunc_al_teslim_et_yonlendirici_menu(ogrenci_bilgisi **ogr_liste_ptr, kitap_bilgisi **kitap_liste_ptr, odunc_kayit_bilgisi **odunc_liste_ptr);
void kitap_ekle_yonlendirici_menu(kitap_bilgisi **kitap_liste_ptr);
void kitap_sil_yonlendirici_menu(kitap_bilgisi **kitap_liste_ptr, kitap_yazar_eslesmesi **ky_dizi_ptr, int *ky_dizi_boyut_ptr);
void kitap_guncelle_yonlendirici_menu(kitap_bilgisi **kitap_liste_ptr);
void kitap_bilgi_goruntule_yonlendirici_detay(kitap_bilgisi **kitap_liste_ptr);
void raftaki_kitaplari_yonlendirici_menu(kitap_bilgisi **kitap_liste_ptr);
void zamaninda_teslim_edilmeyen_yonlendirici_menu(odunc_kayit_bilgisi **odunc_liste_ptr, kitap_bilgisi **kitap_liste_ptr, ogrenci_bilgisi **ogr_liste_ptr);
void kitap_yazar_eslestir_yonlendirici_detay(kitap_bilgisi **kitap_liste_ptr, yazar_bilgisi **yazar_liste_ptr, kitap_yazar_eslesmesi **ky_dizi_ptr, int *ky_dizi_boyut_ptr);
void kitabinyazarini_guncelle_yonlendirici_detay(kitap_bilgisi **kitap_liste_ptr, yazar_bilgisi **yazar_liste_ptr, kitap_yazar_eslesmesi **ky_dizi_ptr, int *ky_dizi_boyut_ptr);

void yazar_ekle_yonlendirici_ana(yazar_bilgisi **liste_basi_ptr, kitap_yazar_eslesmesi** d, int* s) { *liste_basi_ptr = yazar_ekle_fonksiyonu(*liste_basi_ptr); }
void yazar_sil_yonlendirici_ana(yazar_bilgisi **liste_basi_ptr, kitap_yazar_eslesmesi **dizi_ptr, int *dizi_boyut_ptr) { *liste_basi_ptr = yazar_sil_fonksiyonu(*liste_basi_ptr, dizi_ptr, dizi_boyut_ptr); }
void yazar_guncelle_yonlendirici_ana(yazar_bilgisi **liste_basi_ptr, kitap_yazar_eslesmesi** d, int* s) { *liste_basi_ptr = yazar_guncelle_fonksiyonu(*liste_basi_ptr); }
void yazar_listele_yonlendirici_ana(yazar_bilgisi **liste_basi_ptr, kitap_yazar_eslesmesi** d, int* s) { tum_yazarlari_goster(*liste_basi_ptr); }
void yazar_bilgi_goruntule_yonlendirici_ana(yazar_bilgisi **liste_basi_ptr, kitap_bilgisi **kitap_listesi_ptr, kitap_yazar_eslesmesi **ky_dizi_ptr, int *ky_dizi_boyut_ptr) { yazar_bilgisi_goruntule_menu(*liste_basi_ptr, *kitap_listesi_ptr, *ky_dizi_ptr, *ky_dizi_boyut_ptr); }
void ogrenci_ekle_yonlendirici_ana(ogrenci_bilgisi **liste_basi_ptr, ogrenci_bilgisi **liste_sonu_ptr) { *liste_basi_ptr = ogrenci_ekle_fonksiyonu(*liste_basi_ptr, liste_sonu_ptr); }
void ogrenci_sil_yonlendirici_ana(ogrenci_bilgisi **liste_basi_ptr, ogrenci_bilgisi **liste_sonu_ptr, odunc_kayit_bilgisi **odunc_ptr, kitap_bilgisi **kitap_ptr) { *liste_basi_ptr = ogrenci_sil_fonksiyonu(*liste_basi_ptr, liste_sonu_ptr, *odunc_ptr, *kitap_ptr); }
void ogrenci_guncelle_yonlendirici_ana(ogrenci_bilgisi **liste_basi_ptr) { *liste_basi_ptr = ogrenci_guncelle_fonksiyonu(*liste_basi_ptr); }
void ogrenci_bilgi_goruntule_yonlendirici_menu(ogrenci_bilgisi **liste_basi_ptr, odunc_kayit_bilgisi **odunc_ptr) { ogrenci_bilgisi_goruntule(*liste_basi_ptr, *odunc_ptr); }
void kitap_teslim_etmemis_ogrencileri_yonlendirici_menu(kitap_bilgisi **kitap_ptr, ogrenci_bilgisi **ogr_bas_ptr) { kitap_teslim_etmemis_ogrencileri_listele(*kitap_ptr, *ogr_bas_ptr); }
void cezali_ogrencileri_yonlendirici_menu(ogrenci_bilgisi **liste_basi_ptr) { cezali_ogrencileri_listele(*liste_basi_ptr); }
void tum_ogrencileri_listele_yonlendirici_menu(ogrenci_bilgisi **liste_basi_ptr) { tum_ogrencileri_goster(*liste_basi_ptr); }
void kitap_odunc_al_teslim_et_yonlendirici_menu(ogrenci_bilgisi **ogr_liste_ptr, kitap_bilgisi **kitap_liste_ptr, odunc_kayit_bilgisi **odunc_liste_ptr) { kitap_odunc_al_teslim_et_arayuzu(*ogr_liste_ptr, *kitap_liste_ptr, odunc_liste_ptr); }
void kitap_ekle_yonlendirici_menu(kitap_bilgisi **kitap_liste_ptr) { *kitap_liste_ptr = kitap_ekle_fonksiyonu(*kitap_liste_ptr); }
void kitap_sil_yonlendirici_menu(kitap_bilgisi **kitap_liste_ptr, kitap_yazar_eslesmesi **ky_dizi_ptr, int *ky_dizi_boyut_ptr) { *kitap_liste_ptr = kitap_sil_fonksiyonu(*kitap_liste_ptr, ky_dizi_ptr, ky_dizi_boyut_ptr); }
void kitap_guncelle_yonlendirici_menu(kitap_bilgisi **kitap_liste_ptr) { *kitap_liste_ptr = kitap_guncelle_fonksiyonu(*kitap_liste_ptr); }
void kitap_bilgi_goruntule_yonlendirici_detay(kitap_bilgisi **kitap_liste_ptr) { kitap_bilgisi_goruntule_menu(*kitap_liste_ptr); }
void raftaki_kitaplari_yonlendirici_menu(kitap_bilgisi **kitap_liste_ptr) { raftaki_kitaplari_listele(*kitap_liste_ptr); }
void zamaninda_teslim_edilmeyen_yonlendirici_menu(odunc_kayit_bilgisi **odunc_liste_ptr, kitap_bilgisi **kitap_liste_ptr, ogrenci_bilgisi **ogr_liste_ptr) { zamaninda_teslim_edilmeyen_kitaplari_listele(*odunc_liste_ptr, *kitap_liste_ptr, *ogr_liste_ptr); }
void kitap_yazar_eslestir_yonlendirici_detay(kitap_bilgisi **kitap_liste_ptr, yazar_bilgisi **yazar_liste_ptr, kitap_yazar_eslesmesi **ky_dizi_ptr, int *ky_dizi_boyut_ptr) { kitap_yazar_eslestir_fonksiyonu(ky_dizi_ptr, ky_dizi_boyut_ptr, *kitap_liste_ptr, *yazar_liste_ptr); }
void kitabinyazarini_guncelle_yonlendirici_detay(kitap_bilgisi **kitap_liste_ptr, yazar_bilgisi **yazar_liste_ptr, kitap_yazar_eslesmesi **ky_dizi_ptr, int *ky_dizi_boyut_ptr) { kitabinyazarini_guncelle_fonksiyonu(ky_dizi_ptr, ky_dizi_boyut_ptr, *kitap_liste_ptr, *yazar_liste_ptr); }

int main() {
    srand((unsigned int)time(NULL));
    yazar_bilgisi *yazar_listesi_ana_basi = NULL;
    ogrenci_bilgisi *ogrenci_listesi_ana_basi = NULL;
    ogrenci_bilgisi *ogrenci_listesi_ana_sonu = NULL;
    kitap_bilgisi *kitap_listesi_ana_basi = NULL;
    kitap_yazar_eslesmesi *kitap_yazar_dizisi_ana = NULL;
    int kitap_yazar_dizisi_eleman_sayisi = 0;
    odunc_kayit_bilgisi *odunc_kayit_listesi_ana_basi = NULL;
    printf("Kutuphane Otomasyon Sistemi baslatiliyor...\nVeriler dosyalardan yukleniyor...\n");
    yazar_listesi_ana_basi = yazarlari_diskten_bellege_al(YAZARLAR_DOSYASI);
    ogrenci_listesi_ana_basi = ogrencileri_diskten_bellege_al(OGRENCILER_DOSYASI, &ogrenci_listesi_ana_sonu);
    printf("DEBUG: kitaplari_diskten_bellege_al CAGIRILMADAN HEMEN ONCE\n");
    fflush(stdout);
    kitap_listesi_ana_basi = kitaplari_diskten_bellege_al(KITAPLAR_ANA_DOSYASI, KITAP_KOPYALARI_DOSYASI);
    printf("DEBUG: kitaplari_diskten_bellege_al CAGIRILDIKTAN HEMEN SONRA\n");
    if (kitap_listesi_ana_basi == NULL) {
        printf("DEBUG: kitap_listesi_ana_basi NULL olarak dondu.\n");
    } else {
        printf("DEBUG: kitap_listesi_ana_basi NULL DEGIL, ilk kitap adi: %s\n", kitap_listesi_ana_basi->kitap_ad);
    }
    fflush(stdout);
    kitap_yazar_dizisi_ana = kitap_yazar_iliskilerini_diskten_bellege_al(KITAP_YAZAR_DOSYASI, &kitap_yazar_dizisi_eleman_sayisi);
    odunc_kayit_listesi_ana_basi = odunc_kayitlarini_diskten_bellege_al(ODUNC_ISLEMLERI_DOSYASI);
    printf("\nVeri yukleme tamamlandi.\n");
    int ana_secim = -1;
    for (;;) {
        printf("\nANA MENU\n------------------------------------\n1- Ogrenci Islemleri\n2- Kitap Islemleri\n3- Yazar Islemleri\n0- Cikis\n------------------------------------\n");
        ana_secim = kullanicidan_sayi_al_ozel("Seciminiz");
        if (ana_secim == 1) {
            int ogr_alt_secim;
            for(;;) {
                printf("\n  OGRENCI ISLEMLERI\n  --------------------------------\n  1- Ekle  2- Sil  3- Guncelle\n  4- Bilgi Goruntule\n  5- Teslim Etmeyenler\n  6- Cezalilar\n  7- Tum Ogrenciler\n  8- Odunc Al/Teslim Et\n  0- Ana Menuye Don\n  --------------------------------\n");
                ogr_alt_secim = kullanicidan_sayi_al_ozel("  Ogrenci islemi"); if (ogr_alt_secim == 0) break;
                switch(ogr_alt_secim) {
                    case 1: ogrenci_ekle_yonlendirici_ana(&ogrenci_listesi_ana_basi, &ogrenci_listesi_ana_sonu); break;
                    case 2: ogrenci_sil_yonlendirici_ana(&ogrenci_listesi_ana_basi, &ogrenci_listesi_ana_sonu, &odunc_kayit_listesi_ana_basi, &kitap_listesi_ana_basi); break;
                    case 3: ogrenci_guncelle_yonlendirici_ana(&ogrenci_listesi_ana_basi); break;
                    case 4: ogrenci_bilgi_goruntule_yonlendirici_menu(&ogrenci_listesi_ana_basi, &odunc_kayit_listesi_ana_basi); break;
                    case 5: kitap_teslim_etmemis_ogrencileri_yonlendirici_menu(&kitap_listesi_ana_basi, &ogrenci_listesi_ana_basi); break;
                    case 6: cezali_ogrencileri_yonlendirici_menu(&ogrenci_listesi_ana_basi); break;
                    case 7: tum_ogrencileri_listele_yonlendirici_menu(&ogrenci_listesi_ana_basi); break;
                    case 8: kitap_odunc_al_teslim_et_yonlendirici_menu(&ogrenci_listesi_ana_basi, &kitap_listesi_ana_basi, &odunc_kayit_listesi_ana_basi); break;
                    default: printf("Gecersiz.\n");
                }
            }
        } else if (ana_secim == 2) {
            int kitap_alt_secim;
             for(;;) {
                printf("\n  KITAP ISLEMLERI\n  --------------------------------\n  1- Ekle  2- Sil  3- Guncelle\n  4- Bilgi Goruntule\n  5- Raftaki Kitaplar\n  6- Geciken Kitaplar\n  7- Kitap-Yazar Eslestir\n  8- Kitabin Yazarini Guncelle\n  0- Ana Menuye Don\n  --------------------------------\n");
                kitap_alt_secim = kullanicidan_sayi_al_ozel("  Kitap islemi"); if(kitap_alt_secim == 0) break;
                switch(kitap_alt_secim) {
                    case 1: kitap_ekle_yonlendirici_menu(&kitap_listesi_ana_basi); break;
                    case 2: kitap_sil_yonlendirici_menu(&kitap_listesi_ana_basi, &kitap_yazar_dizisi_ana, &kitap_yazar_dizisi_eleman_sayisi); break;
                    case 3: kitap_guncelle_yonlendirici_menu(&kitap_listesi_ana_basi); break;
                    case 4: kitap_bilgi_goruntule_yonlendirici_detay(&kitap_listesi_ana_basi); break;
                    case 5: raftaki_kitaplari_yonlendirici_menu(&kitap_listesi_ana_basi); break;
                    case 6: zamaninda_teslim_edilmeyen_yonlendirici_menu(&odunc_kayit_listesi_ana_basi, &kitap_listesi_ana_basi, &ogrenci_listesi_ana_basi); break;
                    case 7: kitap_yazar_eslestir_yonlendirici_detay(&kitap_listesi_ana_basi, &yazar_listesi_ana_basi, &kitap_yazar_dizisi_ana, &kitap_yazar_dizisi_eleman_sayisi); break;
                    case 8: kitabinyazarini_guncelle_yonlendirici_detay(&kitap_listesi_ana_basi, &yazar_listesi_ana_basi, &kitap_yazar_dizisi_ana, &kitap_yazar_dizisi_eleman_sayisi); break;
                    default: printf("Gecersiz.\n");
                }
             }
        } else if (ana_secim == 3) {
            int yazar_alt_secim;
            for(;;) {
                printf("\n  YAZAR ISLEMLERI\n  --------------------------------\n  1- Ekle  2- Sil  3- Guncelle\n  4- Tum Yazarlar\n  5- Yazar Bilgisi Goruntuleme\n  0- Ana Menuye Don\n  --------------------------------\n");
                yazar_alt_secim = kullanicidan_sayi_al_ozel("  Yazar islemi"); if (yazar_alt_secim == 0) break;
                switch(yazar_alt_secim) {
                    case 1: yazar_ekle_yonlendirici_ana(&yazar_listesi_ana_basi, NULL, NULL); break;
                    case 2: yazar_sil_yonlendirici_ana(&yazar_listesi_ana_basi, &kitap_yazar_dizisi_ana, &kitap_yazar_dizisi_eleman_sayisi); break;
                    case 3: yazar_guncelle_yonlendirici_ana(&yazar_listesi_ana_basi, NULL, NULL); break;
                    case 4: yazar_listele_yonlendirici_ana(&yazar_listesi_ana_basi, NULL, NULL); break;
                    case 5: yazar_bilgi_goruntule_yonlendirici_ana(&yazar_listesi_ana_basi, &kitap_listesi_ana_basi, &kitap_yazar_dizisi_ana, &kitap_yazar_dizisi_eleman_sayisi); break;
                    default: printf("Gecersiz.\n");
                }
            }
        } else if (ana_secim == 0) { printf("Programdan cikiliyor...\n"); break; }
        else printf("Ana menu icin gecersiz secim.\n");
    }
    printf("\nBellek temizleniyor...\n");
    tum_yazarlari_bellekten_sil(&yazar_listesi_ana_basi);
    tum_ogrencileri_bellekten_sil(&ogrenci_listesi_ana_basi, &ogrenci_listesi_ana_sonu);
    tum_kitaplari_bellekten_sil(&kitap_listesi_ana_basi);
    tum_kitap_yazar_iliskilerini_bellekten_sil(&kitap_yazar_dizisi_ana, &kitap_yazar_dizisi_eleman_sayisi);
    tum_odunc_kayitlarini_bellekten_sil(&odunc_kayit_listesi_ana_basi);
    printf("\nBellek temizlendi. Kutuphane Otomasyonu sonlandirildi.\n");
    return 0;
}