# 11 — Hazır UI çizim sırası

ui.c, packages.c içinde exploration.c'den önce birleştirilir; diyalog da
MagUIPanel ortak panel çizimini kullanır. Sabit tema zemin/sınır/gölge,
ayarlanabilir mag_ui_accent ile tamamlanır. UITitle/UIStatus/UIHint küçük
sabit tamponlara kopyalar; kullanıcının geçici dizgesine adres tutulmaz.

MagBeginUI kare başında tamponları temizler. Game istekleri doldurur.
MagEndPackages dünyayı ve varsa diyaloğu çizer. Ardından MagDrawUI ve
MagDrawInventory, en son MagDrawFade çalışır. Böylece kamera uzayındaki
nesneler HUD'ı örtemez. Diyalog açıkken alt çubuk ve envanter atlanır.

Rect/Text anında çizilir.
Bu paket genel UI ağacı, otomatik yerleşim veya modal odak sistemi değildir.
Tek 1280×720 mantıksal yüzeye yönelik hazır bileşenlerdir. Metin aynı bitmap
alfabeyi kullanır. UIAccent yüksek baytı maskeler; tam alfa teması yoktur.

MagUIConsumeClick game_api.c içindedir; etkin input bağlamını ve ortak
mag_click_used bayrağını kontrol eder. Mouse hareket etmiş olsa bile basma
koordinatı kullanılır. Genel Game içindeki Button çağrısı daha önce bu
kenarı tüketebilir; tam odak/olay yönlendirmesi sonraki ayrı iştir.

ui_tests gerçek framebuffer üzerinde vurgu şeridi/alt paneli, karelik
istek sıfırlamasını, metin sınırlarını ve enum kimliklerini denetler.
Görsel kontrol gerçek çiziciden alınan build/inventory.png ile yapılır.
Örnek ikonlar tools/generate_item_icons.ps1 ile üretilmiş özgün basit
piksel şekilleridir. Yeni ikon eklemek bu betiği çalıştırmayı gerektirmez;
PNG'yi data/icons içine koymak yeterlidir.
