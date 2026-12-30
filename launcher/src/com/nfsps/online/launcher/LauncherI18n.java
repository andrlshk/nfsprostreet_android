package com.nfsps.online.launcher;

import java.util.HashMap;
import java.util.Locale;
import java.util.Map;

/**
 * 15 launcher languages matching NFSHPR's I18n.java verbatim, with English fallback & RTL support,
 * plus the EA NFS ProStreet in-game registry language table (game_lang in rt_cfg.txt).
 */
public final class LauncherI18n {
    public static final class LangItem {
        public final String code;
        public final String nativeName;
        public LangItem(String code, String nativeName) {
            this.code = code;
            this.nativeName = nativeName;
        }
    }

    public static final LangItem[] LANGUAGES = new LangItem[] {
            new LangItem("en", "English"),
            new LangItem("ru", "Русский"),
            new LangItem("es", "Español"),
            new LangItem("pt-BR", "Português (BR)"),
            new LangItem("uk", "Українська"),
            new LangItem("id", "Bahasa Indonesia"),
            new LangItem("tr", "Türkçe"),
            new LangItem("zh-CN", "简体中文"),
            new LangItem("pl", "Polski"),
            new LangItem("de", "Deutsch"),
            new LangItem("fr", "Français"),
            new LangItem("it", "Italiano"),
            new LangItem("zh-TW", "繁體中文"),
            new LangItem("vi", "Tiếng Việt"),
            new LangItem("fil", "Filipino"),
            new LangItem("ar", "العربية"),
    };

    public static final LangItem[] GAME_LANGS = new LangItem[] {
            new LangItem("English", "English"),
            new LangItem("Russian", "Русский"),
            new LangItem("German", "Deutsch"),
            new LangItem("French", "Français"),
            new LangItem("Spanish", "Español"),
            new LangItem("Italian", "Italiano"),
            new LangItem("Polish", "Polski"),
            new LangItem("Dutch", "Nederlands"),
            new LangItem("Swedish", "Svenska"),
            new LangItem("Danish", "Dansk"),
            new LangItem("Finnish", "Suomi"),
            new LangItem("Czech", "Čeština"),
            new LangItem("Hungarian", "Magyar"),
            new LangItem("Mexican", "Español (MX)"),
    };

    private static final Map<String, Map<String, String>> DICT = new HashMap<>();

    static {
        put("en", "MAIN MENU", "PLAY", "GRAPHICS", "LANGUAGE", "CONTROLS", "AUDIO", "FILES & SAVES", "LOGS", "EXIT",
                "SELECT", "BACK", "LAUNCH GAME", "VULKAN DRIVER", "IMPORT DRIVER (.SO / .ZIP)",
                "LAUNCHER LANGUAGE", "GAME LANGUAGE", "ADD LOCALIZATION (.ZIP)",
                "SYSTEM VULKAN", "TURNIP MESA 27 (BUNDLED)", "BINDLESS TEXTURES", "FP16 SHADERS",
                "MOTION BLUR", "PREPASS OPT", "FG LIVENESS", "PASS TIMESTAMPS",
                "TOUCH OPACITY", "TOUCH SCALE", "VIBRATION", "MASTER VOLUME",
                "RESCAN DATA", "BACKUP CONFIG", "COPY LOG", "GRANT ACCESS",
                "DATA READY", "DATA MISSING", "STORAGE OK", "STORAGE DENIED", "ON", "OFF", "ACTIVE");
        put("ru", "ГЛАВНОЕ МЕНЮ", "ИГРАТЬ", "ГРАФИКА", "ЯЗЫК", "УПРАВЛЕНИЕ", "ЗВУК", "ФАЙЛЫ И СЕЙВЫ", "ЛОГИ", "ВЫХОД",
                "ВЫБОР", "НАЗАД", "ЗАПУСК ИГРЫ", "ДРАЙВЕР VULKAN", "ИМПОРТ ДРАЙВЕРА (.SO / .ZIP)",
                "ЯЗЫК ЛАУНЧЕРА", "ЯЗЫК В ИГРЕ", "ДОБАВИТЬ ЛОКАЛИЗАЦИЮ (.ZIP)",
                "СИСТЕМНЫЙ VULKAN", "TURNIP MESA 27 (ВСТРОЕН)", "BINDLESS ТЕКСТУРЫ", "FP16 ШЕЙДЕРЫ",
                "РАЗМЫТИЕ В ДВИЖ.", "ОПТИМ. PREPASS", "FG LIVENESS", "ТАЙМЕРЫ ПАССОВ",
                "ПРОЗРАЧНОСТЬ КНОПОК", "МАСШТАБ КНОПОК", "ВИБРАЦИЯ", "ГРОМКОСТЬ",
                "ПЕРЕСКАНИРОВАТЬ", "БЭКАП КОНФИГА", "КОПИРОВАТЬ ЛОГ", "ВЫДАТЬ ДОСТУП",
                "ДАННЫЕ ГОТОВЫ", "НЕТ ДАННЫХ", "ДОСТУП ОК", "НЕТ ДОСТУПА", "ВКЛ", "ВЫКЛ", "АКТИВЕН");
        put("uk", "ГОЛОВНЕ МЕНЮ", "ГРАТИ", "ГРАФІКА", "МОВА", "КЕРУВАННЯ", "ЗВУК", "ФАЙЛИ Й СЕЙВИ", "ЛОГИ", "ВИХІД",
                "ВИБІР", "НАЗАД", "ЗАПУСК ГРИ", "ДРАЙВЕР VULKAN", "ІМПОРТ ДРАЙВЕРА (.SO / .ZIP)",
                "МОВА ЛАУНЧЕРА", "МОВА В ГРІ", "ДОДАТИ ЛОКАЛІЗАЦІЮ (.ZIP)",
                "СИСТЕМНИЙ VULKAN", "TURNIP MESA 27", "BINDLESS ТЕКСТУРИ", "FP16 ШЕЙДЕРИ",
                "РОЗМИТТЯ РУХУ", "ОПТИМ. PREPASS", "FG LIVENESS", "ТАЙМЕРИ ПАСІВ",
                "ПРОЗОРІСТЬ КНОПОК", "МАСШТАБ КНОПОК", "ВІБРАЦІЯ", "ГУЧНІСТЬ",
                "ПЕРЕСКАНУВАТИ", "БЕКАП КОНФІГУ", "КОПІЮВАТИ ЛОГ", "НАДАТИ ДОСТУП",
                "ДАНІ ГОТОВІ", "НЕМАЄ ДАНИХ", "ДОСТУП ОК", "НЕМАЄ ДОСТУПУ", "УВІМК", "ВИМК", "АКТИВНИЙ");
        put("es", "MENÚ PRINCIPAL", "JUGAR", "GRÁFICOS", "IDIOMA", "CONTROLES", "AUDIO", "ARCHIVOS", "REGISTROS", "SALIR",
                "ELEGIR", "ATRÁS", "INICIAR JUEGO", "DRIVER VULKAN", "IMPORTAR DRIVER (.SO / .ZIP)",
                "IDIOMA DEL LAUNCHER", "IDIOMA DEL JUEGO", "AÑADIR LOCALIZACIÓN (.ZIP)",
                "VULKAN DEL SISTEMA", "TURNIP MESA 27", "TEXTURAS BINDLESS", "SHADERS FP16",
                "DESENFOQUE MOV.", "OPT. PREPASS", "FG LIVENESS", "TIMESTAMPS GPU",
                "OPACIDAD BOTONES", "ESCALA BOTONES", "VIBRACIÓN", "VOLUMEN",
                "REESCANEAR", "COPIA CONFIG", "COPIAR LOG", "DAR PERMISO",
                "DATOS LISTOS", "FALTAN DATOS", "ALMACEN. OK", "SIN PERMISO", "ON", "OFF", "ACTIVO");
        put("pt-BR", "MENU PRINCIPAL", "JOGAR", "GRÁFICOS", "IDIOMA", "CONTROLES", "ÁUDIO", "ARQUIVOS", "LOGS", "SAIR",
                "SELECIONAR", "VOLTAR", "INICIAR JOGO", "DRIVER VULKAN", "IMPORTAR DRIVER (.SO / .ZIP)",
                "IDIOMA DO LAUNCHER", "IDIOMA DO JOGO", "ADICIONAR LOCALIZAÇÃO (.ZIP)",
                "VULKAN DO SISTEMA", "TURNIP MESA 27", "TEXTURAS BINDLESS", "SHADERS FP16",
                "MOTION BLUR", "PREPASS OPT", "FG LIVENESS", "TIMESTAMPS GPU",
                "OPACIDADE", "ESCALA", "VIBRAÇÃO", "VOLUME",
                "REESCANEAR", "BACKUP CONFIG", "COPIAR LOG", "PERMITIR ACESSO",
                "DADOS PRONTOS", "SEM DADOS", "ACESSO OK", "NEGADO", "LIG", "DESL", "ATIVO");
        put("de", "HAUPTMENÜ", "SPIELEN", "GRAFIK", "SPRACHE", "STEUERUNG", "AUDIO", "DATEIEN", "LOGS", "BEENDEN",
                "WÄHLEN", "ZURÜCK", "SPIEL STARTEN", "VULKAN-TREIBER", "TREIBER IMPORTIEREN (.SO/.ZIP)",
                "LAUNCHER-SPRACHE", "SPIELSPRACHE", "LOKALISIERUNG (.ZIP)",
                "SYSTEM-VULKAN", "TURNIP MESA 27", "BINDLESS TEXTUREN", "FP16 SHADER",
                "BEWEGUNGSUNSCH.", "PREPASS OPT", "FG LIVENESS", "PASS TIMESTAMPS",
                "DECKKRAFT", "SKALIERUNG", "VIBRATION", "LAUTSTÄRKE",
                "NEU SCANNEN", "BACKUP", "LOG KOPIEREN", "ZUGRIFF GEBEN",
                "DATEN BEREIT", "DATEN FEHLEN", "SPEICHER OK", "VERWEIGERT", "AN", "AUS", "AKTIV");
        put("fr", "MENU PRINCIPAL", "JOUER", "GRAPHISMES", "LANGUE", "COMMANDES", "AUDIO", "FICHIERS", "LOGS", "QUITTER",
                "CHOISIR", "RETOUR", "LANCER", "PILOTE VULKAN", "IMPORTER PILOTE (.SO/.ZIP)",
                "LANGUE LAUNCHER", "LANGUE DU JEU", "AJOUTER LOCALISATION (.ZIP)",
                "VULKAN SYSTÈME", "TURNIP MESA 27", "TEXTURES BINDLESS", "SHADERS FP16",
                "FLOU DE MOUV.", "PREPASS OPT", "FG LIVENESS", "TIMESTAMPS GPU",
                "OPACITÉ", "ÉCHELLE", "VIBRATION", "VOLUME",
                "RESCANNER", "SAUVEGARDER", "COPIER LOG", "AUTORISER",
                "DONNÉES OK", "MANQUANT", "ACCÈS OK", "REFUSÉ", "OUI", "NON", "ACTIF");
        put("it", "MENU PRINCIPALE", "GIOCA", "GRAFICA", "LINGUA", "COMANDI", "AUDIO", "FILE", "LOG", "ESCI",
                "SCEGLI", "INDIETRO", "AVVIA GIOCO", "DRIVER VULKAN", "IMPORTA DRIVER (.SO/.ZIP)",
                "LINGUA LAUNCHER", "LINGUA GIOCO", "AGGIUNGI LINGUA (.ZIP)",
                "VULKAN SISTEMA", "TURNIP MESA 27", "TEXTURE BINDLESS", "SHADER FP16",
                "MOTION BLUR", "PREPASS OPT", "FG LIVENESS", "TIMESTAMPS GPU",
                "OPACITÀ", "SCALA", "VIBRAZIONE", "VOLUME",
                "RISCANSIONA", "BACKUP", "COPIA LOG", "CONCEDI ACCESSO",
                "DATI PRONTI", "DATI ASSENTI", "ACCESSO OK", "NEGATO", "ON", "OFF", "ATTIVO");
        put("pl", "MENU GŁÓWNE", "GRAJ", "GRAFIKA", "JĘZYK", "STEROWANIE", "AUDIO", "PLIKI", "LOGI", "WYJŚCIE",
                "WYBIERZ", "WSTECZ", "URUCHOM GRĘ", "STEROWNIK VULKAN", "IMPORTUJ (.SO/.ZIP)",
                "JĘZYK LAUNCHERA", "JĘZYK W GRZE", "DODAJ LOKALIZACJĘ (.ZIP)",
                "SYSTEM VULKAN", "TURNIP MESA 27", "BINDLESS", "SHADER FP16",
                "MOTION BLUR", "PREPASS OPT", "FG LIVENESS", "TIMESTAMPS GPU",
                "PRZEZROCZYSTOŚĆ", "SKALA", "WIBRACJE", "GŁOŚNOŚĆ",
                "ODŚWIEŻ", "KOPIA CONFIG", "KOPIUJ LOG", "DAJ DOSTĘP",
                "DANE GOTOWE", "BRAK DANYCH", "DOSTĘP OK", "BRAK", "WŁ", "WYŁ", "AKTYWNY");
        put("tr", "ANA MENÜ", "OYNA", "GRAFİK", "DİL", "KONTROLLER", "SES", "DOSYALAR", "KAYITLAR", "ÇIKIŞ",
                "SEÇ", "GERİ", "OYUNU BAŞLAT", "VULKAN SÜRÜCÜ", "SÜRÜCÜ EKLE (.SO/.ZIP)",
                "BAŞLATICI DİLİ", "OYUN DİLİ", "YERELLEŞTİRME EKLE (.ZIP)",
                "SİSTEM VULKAN", "TURNIP MESA 27", "BINDLESS", "FP16 SHADER",
                "MOTION BLUR", "PREPASS OPT", "FG LIVENESS", "GPU ZAMANLAYICI",
                "SAYDAMLIK", "ÖLÇEK", "TİTREŞİM", "SES",
                "YENİDEN TARA", "YEDEKLE", "LOG KOPYALA", "İZİN VER",
                "VERİ HAZIR", "VERİ EKSİK", "İZİN OK", "YOK", "AÇIK", "KAPALI", "AKTİF");
        put("id", "MENU UTAMA", "MAIN", "GRAFIS", "BAHASA", "KONTROL", "AUDIO", "BERKAS", "LOG", "KELUAR",
                "PILIH", "KEMBALI", "MULAI GAME", "DRIVER VULKAN", "IMPOR DRIVER (.SO/.ZIP)",
                "BAHASA LAUNCHER", "BAHASA GAME", "TAMBAH LOKALISASI (.ZIP)",
                "VULKAN SISTEM", "TURNIP MESA 27", "BINDLESS", "SHADER FP16",
                "MOTION BLUR", "PREPASS OPT", "FG LIVENESS", "TIMESTAMPS GPU",
                "OPASITAS", "SKALA", "GETARAN", "VOLUME",
                "PINDAI ULANG", "CADANGKAN", "SALIN LOG", "BERI IZIN",
                "DATA SIAP", "DATA KURANG", "IZIN OK", "DITOLAK", "ON", "OFF", "AKTIF");
        put("vi", "MENU CHÍNH", "CHƠI", "ĐỒ HỌA", "NGÔN NGỮ", "ĐIỀU KHIỂN", "ÂM THANH", "TỆP", "LOG", "THOÁT",
                "CHỌN", "LÙI", "VÀO GAME", "DRIVER VULKAN", "NHẬP DRIVER (.SO/.ZIP)",
                "NGÔN NGỮ LAUNCHER", "NGÔN NGỮ GAME", "THÊM VIỆT HÓA/GÓI (.ZIP)",
                "VULKAN HỆ THỐNG", "TURNIP MESA 27", "BINDLESS", "FP16 SHADER",
                "MOTION BLUR", "PREPASS OPT", "FG LIVENESS", "TIMESTAMPS GPU",
                "ĐỘ MỜ", "TỶ LỆ", "RUNG", "ÂM LƯỢNG",
                "QUÉT LẠI", "SAO LƯU", "SAO CHÉP LOG", "CẤP QUYỀN",
                "DỮ LIỆU OK", "THIẾU DỮ LIỆU", "QUYỀN OK", "TỪ CHỐI", "BẬT", "TẮT", "DÙNG");
        put("fil", "PANGUNAHING MENU", "LARUIN", "GRAPIKO", "WIKA", "KONTROL", "AUDIO", "MGA FILE", "MGA LOG", "LABAS",
                "PILIIN", "BALIK", "SIMULAN ANG LARO", "VULKAN DRIVER", "MAG-IMPORT NG DRIVER (.SO/.ZIP)",
                "WIKA NG LAUNCHER", "WIKA NG LARO", "MAGDAGDAG NG WIKA (.ZIP)",
                "SYSTEM VULKAN", "TURNIP MESA 27", "BINDLESS TEXTURES", "FP16 SHADERS",
                "MOTION BLUR", "PREPASS OPT", "FG LIVENESS", "PASS TIMESTAMPS",
                "OPACITY", "SUKAT", "PANGINIG", "LAKAS NG TUNOG",
                "I-RESCAN", "I-BACKUP", "KOPYAHIN ANG LOG", "BIGYAN NG PAHINTULOT",
                "HANDA ANG DATA", "KULANG ANG DATA", "OK ANG STORAGE", "TINANGGIHAN", "BUKAS", "SARADO", "AKTIBO");
        put("zh-CN", "主菜单", "开始", "画面", "语言", "控制", "音频", "文件", "日志", "退出",
                "选择", "返回", "启动游戏", "VULKAN 驱动", "导入驱动 (.SO/.ZIP)",
                "启动器语言", "游戏语言", "导入语言包 (.ZIP)",
                "系统 VULKAN", "TURNIP MESA 27", "BINDLESS 纹理", "FP16 着色器",
                "动态模糊", "PREPASS 优化", "FG LIVENESS", "GPU 计时",
                "按钮透明度", "按钮大小", "震动", "音量",
                "重新扫描", "备份配置", "复制日志", "授予权限",
                "数据就绪", "缺少数据", "权限正常", "未授权", "开", "关", "使用中");
        put("zh-TW", "主選單", "開始", "畫面", "語言", "控制", "音訊", "檔案", "日誌", "離開",
                "選擇", "返回", "啟動遊戲", "VULKAN 驅動", "匯入驅動 (.SO/.ZIP)",
                "啟動器語言", "遊戲語言", "匯入語言包 (.ZIP)",
                "系統 VULKAN", "TURNIP MESA 27", "BINDLESS 紋理", "FP16 著色器",
                "動態模糊", "PREPASS 優化", "FG LIVENESS", "GPU 計時",
                "按鈕透明度", "按鈕大小", "震動", "音量",
                "重新掃描", "備份設定", "複製日誌", "授予權限",
                "資料就緒", "缺少資料", "權限正常", "未授權", "開", "關", "使用中");
        put("ar", "القائمة الرئيسية", "لعب", "الرسوميات", "اللغة", "التحكم", "الصوت", "الملفات", "السجل", "خروج",
                "اختيار", "رجوع", "تشغيل اللعبة", "تعريف VULKAN", "استيراد تعريف (.SO/.ZIP)",
                "لغة المشغل", "لغة اللعبة", "إضافة تعريب/حزمة (.ZIP)",
                "تعريف النظام", "TURNIP MESA 27", "BINDLESS", "FP16 SHADERS",
                "MOTION BLUR", "PREPASS OPT", "FG LIVENESS", "GPU TIMESTAMPS",
                "الشفافية", "الحجم", "الاهتزاز", "الصوت",
                "إعادة الفحص", "نسخ احتياطي", "نسخ السجل", "منح الإذن",
                "البيانات جاهزة", "بيانات مفقودة", "الإذن متاح", "مرفوض", "تشغيل", "إيقاف", "نشط");
        putExtra("en", "UPDATES", "FEEDBACK", "SELECTED", "CLOSE",
                "HUD & BUTTONS EDITOR", "MOVE / ADD HUD BUTTONS", "GEARBOX TYPE (MANUAL IN-GAME ONLY)",
                "MANUAL — H-PATTERN (R / N / 1–6)", "SEQUENTIAL — BUTTONS (− / +)", "SEQUENTIAL — SWIPE (▲ / ▼)",
                "INVERT SWIPE (DOWN = +)", "AUTOMATIC", "TOUCH CONTROLS",
                "LOCALIZATION / VOICEOVER", "Download a localization / voiceover pack and import the archive (.ZIP / .RAR / .7Z) here or later in Settings:",
                "DOWNLOAD LOCALIZATION (MEGA)", "IMPORT SAVE (.ZIP, WITH BACKUP)", "GAME FILES OK", "nfs.exe MISSING",
                "Tap below to check GitHub Releases", "CHECK FOR UPDATES", "Checking GitHub Releases...", "OPEN RELEASE",
                "BUG REPORTS & COMMUNITY", "OPEN GITHUB (ANDRLSHK)", "OPEN TELEGRAM (@LSHKPORTS)", "LOG COPIED",
                "CONTINUE", "FINISH", "EXTRACTING GAME DATA", "Preparing...", "Files: %d  •  %d MB (archive %d MB)");
        putExtra("ru", "ОБНОВЛЕНИЯ", "СВЯЗЬ", "ВЫБРАНО", "ЗАКРЫТЬ",
                "РЕДАКТОР HUD И КНОПОК", "ДВИГАТЬ / ДОБАВИТЬ КНОПКИ HUD", "ТИП КПП (ТОЛЬКО ДЛЯ РУЧНОЙ В ИГРЕ)",
                "МЕХАНИКА — H-PATTERN (R / N / 1–6)", "СЕКВЕНТАЛКА — КНОПКИ (− / +)", "СЕКВЕНТАЛКА — СВАЙПЫ (▲ / ▼)",
                "ИНВЕРТИРОВАТЬ СВАЙП (ВНИЗ = +)", "АВТОМАТ", "СЕНСОРНОЕ УПРАВЛЕНИЕ",
                "ЛОКАЛИЗАЦИЯ / ОЗВУЧКА", "Скачай пакет локализации / озвучки и добавь архив (.ZIP / .RAR / .7Z) здесь или позже в настройках:",
                "СКАЧАТЬ ЛОКАЛИЗАЦИЮ (MEGA)", "ИМПОРТИРОВАТЬ СЕЙВ (.ZIP, С БЭКАПОМ)", "ФАЙЛЫ ИГРЫ ОК", "НЕТ nfs.exe",
                "Нажми ниже для проверки GitHub Releases", "ПРОВЕРИТЬ ОБНОВЛЕНИЯ", "Проверка GitHub Releases...", "ОТКРЫТЬ РЕЛИЗ",
                "БАГ-РЕПОРТЫ И СООБЩЕСТВО", "ОТКРЫТЬ GITHUB (ANDRLSHK)", "ОТКРЫТЬ TELEGRAM (@LSHKPORTS)", "ЛОГ СКОПИРОВАН",
                "ПРОДОЛЖИТЬ", "ГОТОВО", "РАСПАКОВКА ДАННЫХ ИГРЫ", "Подготовка...", "Файлов: %d  •  %d МБ (архив %d МБ)");
        putExtra("uk", "ОНОВЛЕННЯ", "ЗВ'ЯЗОК", "ВИБРАНО", "ЗАКРИТИ",
                "РЕДАКТОР HUD І КНОПОК", "РУХАТИ / ДОДАТИ КНОПКИ HUD", "ТИП КПП (ЛИШЕ ДЛЯ РУЧНОЇ В ГРІ)",
                "МЕХАНІКА — H-PATTERN (R / N / 1–6)", "СЕКВЕНТАЛКА — КНОПКИ (− / +)", "СЕКВЕНТАЛКА — СВАЙПИ (▲ / ▼)",
                "ІНВЕРТУВАТИ СВАЙП (ВНИЗ = +)", "АВТОМАТ", "СЕНСОРНЕ КЕРУВАННЯ",
                "ЛОКАЛІЗАЦІЯ / ОЗВУЧКА", "Завантаж пакет локалізації / озвучки та додай архів (.ZIP / .RAR / .7Z) тут або пізніше в налаштуваннях:",
                "ЗАВАНТАЖИТИ ЛОКАЛІЗАЦІЮ (MEGA)", "ІМПОРТУВАТИ СЕЙВ (.ZIP, З БЕКАПОМ)", "ФАЙЛИ ГРИ ОК", "НЕМАЄ nfs.exe",
                "Натисни нижче для перевірки GitHub Releases", "ПЕРЕВІРИТИ ОНОВЛЕННЯ", "Перевірка GitHub Releases...", "ВІДКРИТИ РЕЛІЗ",
                "БАГ-РЕПОРТИ Й СПІЛЬНОТА", "ВІДКРИТИ GITHUB (ANDRLSHK)", "ВІДКРИТИ TELEGRAM (@LSHKPORTS)", "ЛОГ СКОПІЙОВАНО",
                "ПРОДОВЖИТИ", "ГОТОВО", "РОЗПАКУВАННЯ ДАНИХ ГРИ", "Підготовка...", "Файлів: %d  •  %d МБ (архів %d МБ)");
        putExtra("es", "ACTUALIZACIONES", "CONTACTO", "ACTIVO", "CERRAR",
                "EDITOR HUD Y BOTONES", "MOVER / AÑADIR BOTONES HUD", "TIPO DE CAMBIO (SOLO MANUAL EN JUEGO)",
                "MANUAL — H-PATTERN (R / N / 1–6)", "SECUENCIAL — BOTONES (− / +)", "SECUENCIAL — DESLIZAR (▲ / ▼)",
                "INVERTIR DESLIZAMIENTO (ABAJO = +)", "AUTOMÁTICO", "CONTROLES TÁCTILES",
                "LOCALIZACIÓN / VOCES", "Descarga un paquete de idioma/voces e importa el archivo (.ZIP / .RAR / .7Z) aquí o después en Ajustes:",
                "DESCARGAR LOCALIZACIÓN (MEGA)", "IMPORTAR PARTIDA (.ZIP, CON BACKUP)", "ARCHIVOS OK", "FALTA nfs.exe",
                "Pulsa abajo para comprobar GitHub Releases", "BUSCAR ACTUALIZACIONES", "Comprobando GitHub Releases...", "ABRIR VERSIÓN",
                "ERRORES Y COMUNIDAD", "ABRIR GITHUB (ANDRLSHK)", "ABRIR TELEGRAM (@LSHKPORTS)", "LOG COPIADO",
                "CONTINUAR", "LISTO", "EXTRAYENDO DATOS", "Preparando...", "Archivos: %d  •  %d MB (archivo %d MB)");
        putExtra("pt-BR", "ATUALIZAÇÕES", "CONTATO", "ATIVO", "FECHAR",
                "EDITOR HUD E BOTÕES", "MOVER / ADICIONAR BOTÕES HUD", "CÂMBIO (SOMENTE MANUAL NO JOGO)",
                "MANUAL — H-PATTERN (R / N / 1–6)", "SEQUENCIAL — BOTÕES (− / +)", "SEQUENCIAL — DESLIZE (▲ / ▼)",
                "INVERTER DESLIZE (BAIXO = +)", "AUTOMÁTICO", "CONTROLES DE TOQUE",
                "LOCALIZAÇÃO / DUBLAGEM", "Baixe um pacote de idioma/dublagem e importe o arquivo (.ZIP / .RAR / .7Z) aqui ou depois em Ajustes:",
                "BAIXAR LOCALIZAÇÃO (MEGA)", "IMPORTAR SAVE (.ZIP, COM BACKUP)", "ARQUIVOS OK", "SEM nfs.exe",
                "Toque abaixo para checar GitHub Releases", "VERIFICAR ATUALIZAÇÕES", "Verificando GitHub Releases...", "ABRIR RELEASE",
                "BUGS E COMUNIDADE", "ABRIR GITHUB (ANDRLSHK)", "ABRIR TELEGRAM (@LSHKPORTS)", "LOG COPIADO",
                "CONTINUAR", "CONCLUIR", "EXTRAINDO DADOS", "Preparando...", "Arquivos: %d  •  %d MB (pacote %d MB)");
        putExtra("de", "UPDATES", "FEEDBACK", "AKTIV", "SCHLIESSEN",
                "HUD- & TASTEN-EDITOR", "HUD-TASTEN BEWEGEN / HINZUFÜGEN", "GETRIEBE (NUR BEI MANUELL IM SPIEL)",
                "MANUELL — H-PATTERN (R / N / 1–6)", "SEQUENTIELL — TASTEN (− / +)", "SEQUENTIELL — WISCHEN (▲ / ▼)",
                "WISCHEN UMKEHREN (UNTEN = +)", "AUTOMATIK", "TOUCH-STEUERUNG",
                "LOKALISIERUNG / SPRACHE", "Lade ein Sprach-/Audio-Paket herunter und importiere das Archiv (.ZIP / .RAR / .7Z) hier oder später:",
                "LOKALISIERUNG LADEN (MEGA)", "SAVE IMPORTIEREN (.ZIP, BACKUP)", "SPIELDATEIEN OK", "nfs.exe FEHLT",
                "Unten tippen für GitHub Releases", "NACH UPDATES SUCHEN", "Prüfe GitHub Releases...", "RELEASE ÖFFNEN",
                "FEHLER & COMMUNITY", "GITHUB ÖFFNEN (ANDRLSHK)", "TELEGRAM ÖFFNEN (@LSHKPORTS)", "LOG KOPIERT",
                "WEITER", "FERTIG", "SPIELDATEN ENTPACKEN", "Vorbereitung...", "Dateien: %d  •  %d MB (Archiv %d MB)");
        putExtra("fr", "MISES À JOUR", "CONTACT", "ACTIF", "FERMER",
                "ÉDITEUR HUD & BOUTONS", "DÉPLACER / AJOUTER BOUTONS HUD", "BOÎTE (MANUELLE EN JEU UNIQUEMENT)",
                "MANUELLE — H-PATTERN (R / N / 1–6)", "SÉQUENTIELLE — BOUTONS (− / +)", "SÉQUENTIELLE — GLISSER (▲ / ▼)",
                "INVERSER GLISSER (BAS = +)", "AUTOMATIQUE", "CONTRÔLES TACTILES",
                "LOCALISATION / VOIX", "Télécharge un pack de langue/voix et importe l'archive (.ZIP / .RAR / .7Z) ici ou plus tard :",
                "TÉLÉCHARGER LOCALISATION (MEGA)", "IMPORTER SAVE (.ZIP, BACKUP)", "FICHIERS OK", "nfs.exe MANQUANT",
                "Appuie ci-dessous pour vérifier GitHub", "VÉRIFIER MISES À JOUR", "Vérification GitHub Releases...", "OUVRIR RELEASE",
                "BUGS & COMMUNAUTÉ", "OUVRIR GITHUB (ANDRLSHK)", "OUVRIR TELEGRAM (@LSHKPORTS)", "LOG COPIÉ",
                "CONTINUER", "TERMINER", "EXTRACTION DES DONNÉES", "Préparation...", "Fichiers : %d  •  %d Mo (archive %d Mo)");
        putExtra("it", "AGGIORNAMENTI", "CONTATTI", "ATTIVO", "CHIUDI",
                "EDITOR HUD E PULSANTI", "SPOSTA / AGGIUNGI PULSANTI HUD", "CAMBIO (SOLO MANUALE IN GIOCO)",
                "MANUALE — H-PATTERN (R / N / 1–6)", "SEQUENZIALE — PULSANTI (− / +)", "SEQUENZIALE — SCORRIMENTO (▲ / ▼)",
                "INVERTI SCORRIMENTO (GIÙ = +)", "AUTOMATICO", "COMANDI TOUCH",
                "LOCALIZZAZIONE / VOCI", "Scarica un pacchetto lingua/voci e importa l'archivio (.ZIP / .RAR / .7Z) qui o dopo nelle impostazioni:",
                "SCARICA LOCALIZZAZIONE (MEGA)", "IMPORTA SAVE (.ZIP, BACKUP)", "FILE OK", "nfs.exe MANCANTE",
                "Tocca sotto per controllare GitHub", "CONTROLLA AGGIORNAMENTI", "Controllo GitHub Releases...", "APRI RELEASE",
                "BUG E COMMUNITY", "APRI GITHUB (ANDRLSHK)", "APRI TELEGRAM (@LSHKPORTS)", "LOG COPIATO",
                "CONTINUA", "FINE", "ESTRAZIONE DATI", "Preparazione...", "File: %d  •  %d MB (archivio %d MB)");
        putExtra("pl", "AKTUALIZACJE", "KONTAKT", "WYBRANO", "ZAMKNIJ",
                "EDYTOR HUD I PRZYCISKÓW", "PRZESUŃ / DODAJ PRZYCISKI HUD", "SKRZYNIA (TYLKO MANUALNA W GRZE)",
                "MANUALNA — H-PATTERN (R / N / 1–6)", "SEKWENCYJNA — PRZYCISKI (− / +)", "SEKWENCYJNA — PRZESUNIĘCIE (▲ / ▼)",
                "ODWRÓĆ GEST (DÓŁ = +)", "AUTOMAT", "STEROWANIE DOTYKOWE",
                "LOKALIZACJA / DUBBING", "Pobierz paczkę język/dubbing i dodaj archiwum (.ZIP / .RAR / .7Z) tutaj lub później w ustawieniach:",
                "POBIERZ LOKALIZACJĘ (MEGA)", "IMPORTUJ ZAPIS (.ZIP, KOPIA)", "PLIKI OK", "BRAK nfs.exe",
                "Kliknij poniżej, aby sprawdzić GitHub", "SPRAWDŹ AKTUALIZACJE", "Sprawdzanie GitHub Releases...", "OTWÓRZ WYDANIE",
                "BŁĘDY I SPOŁECZNOŚĆ", "OTWÓRZ GITHUB (ANDRLSHK)", "OTWÓRZ TELEGRAM (@LSHKPORTS)", "SKOPIOWANO LOG",
                "DALEJ", "GOTOWE", "ROZPAKOWYWANIE DANYCH", "Przygotowanie...", "Pliki: %d  •  %d MB (archiwum %d MB)");
        putExtra("tr", "GÜNCELLEMELER", "İLETİŞİM", "SEÇİLİ", "KAPAT",
                "HUD VE BUTON EDİTÖRÜ", "HUD BUTONLARINI TAŞI / EKLE", "ŞANZIMAN (YALNIZCA OYUNDA MANUEL)",
                "MANUEL — H-PATTERN (R / N / 1–6)", "SIRALI — BUTONLAR (− / +)", "SIRALI — KAYDIRMA (▲ / ▼)",
                "KAYDIRMAYI TERS ÇEVİR (AŞAĞI = +)", "OTOMATİK", "DOKUNMATİK KONTROL",
                "YERELLEŞTİRME / SES", "Yerelleştirme / ses paketi indirip arşivi (.ZIP / .RAR / .7Z) buradan veya ayarlardan ekle:",
                "YERELLEŞTİRME İNDİR (MEGA)", "KAYIT İÇE AKTAR (.ZIP, YEDEKLİ)", "DOSYALAR OK", "nfs.exe EKSİK",
                "GitHub sürümlerini kontrol etmek için dokun", "GÜNCELLEMELERİ KONTROL ET", "GitHub kontrol ediliyor...", "SÜRÜMÜ AÇ",
                "HATA BİLDİRİMİ VE TOPLULUK", "GITHUB AÇ (ANDRLSHK)", "TELEGRAM AÇ (@LSHKPORTS)", "LOG KOPYALANDI",
                "DEVAM", "BİTİR", "OYUN VERİLERİ ÇIKARILIYOR", "Hazırlanıyor...", "Dosya: %d  •  %d MB (arşiv %d MB)");
        putExtra("id", "PEMBARUAN", "KONTAK", "AKTIF", "TUTUP",
                "EDITOR HUD & TOMBOL", "GESER / TAMBAH TOMBOL HUD", "TRANSMISI (KHUSUS MANUAL DI GAME)",
                "MANUAL — H-PATTERN (R / N / 1–6)", "SEKUENSIAL — TOMBOL (− / +)", "SEKUENSIAL — USAP (▲ / ▼)",
                "BALIK ARAH USAP (BAWAH = +)", "OTOMATIS", "KONTROL SENTUH",
                "LOKALISASI / SUARA", "Unduh paket bahasa/suara lalu impor arsip (.ZIP / .RAR / .7Z) di sini atau nanti di Pengaturan:",
                "UNDUH LOKALISASI (MEGA)", "IMPOR SAVE (.ZIP, BACKUP)", "BERKAS OK", "nfs.exe HILANG",
                "Ketuk di bawah untuk cek GitHub Releases", "CEK PEMBARUAN", "Memeriksa GitHub Releases...", "BUKA RILIS",
                "LAPOR BUG & KOMUNITAS", "BUKA GITHUB (ANDRLSHK)", "BUKA TELEGRAM (@LSHKPORTS)", "LOG DISALIN",
                "LANJUT", "SELESAI", "MENGEKSTRAK DATA GAME", "Menyiapkan...", "Berkas: %d  •  %d MB (arsip %d MB)");
        putExtra("vi", "CẬP NHẬT", "LIÊN HỆ", "ĐÃ CHỌN", "ĐÓNG",
                "TRÌNH SỬA HUD & NÚT", "DI CHUYỂN / THÊM NÚT HUD", "HỘP SỐ (CHỈ KHI CHỌN TAY TRONG GAME)",
                "SỐ SÀN — H-PATTERN (R / N / 1–6)", "TUẦN TỰ — NÚT (− / +)", "TUẦN TỰ — VUỐT (▲ / ▼)",
                "ĐẢO CHIỀU VUỐT (XUỐNG = +)", "TỰ ĐỘNG", "ĐIỀU KHIỂN CẢM ỨNG",
                "VIỆT HÓA / LỒNG TIẾNG", "Tải gói ngôn ngữ/âm thanh và nhập tệp (.ZIP / .RAR / .7Z) tại đây hoặc sau trong Cài đặt:",
                "TẢI GÓI NGÔN NGỮ (MEGA)", "NHẬP SAVE (.ZIP, SAO LƯU)", "DỮ LIỆU OK", "THIẾU nfs.exe",
                "Chạm bên dưới để kiểm tra GitHub Releases", "KIỂM TRA CẬP NHẬT", "Đang kiểm tra GitHub...", "MỞ BẢN PHÁT HÀNH",
                "BÁO LỖI & CỘNG ĐỒNG", "MỞ GITHUB (ANDRLSHK)", "MỞ TELEGRAM (@LSHKPORTS)", "ĐÃ SAO CHÉP LOG",
                "TIẾP TỤC", "XONG", "ĐANG GIẢI NÉN DỮ LIỆU", "Đang chuẩn bị...", "Tệp: %d  •  %d MB (gói %d MB)");
        putExtra("fil", "MGA UPDATE", "FEEDBACK", "NAPILI", "ISARA",
                "EDITOR NG HUD AT BUTTON", "ILIPAT / MAGDAGDAG NG HUD", "URI NG KAMBYO (MANUAL LANG SA LARO)",
                "MANUAL — H-PATTERN (R / N / 1–6)", "SEQUENTIAL — BUTTON (− / +)", "SEQUENTIAL — SWIPE (▲ / ▼)",
                "BALIKTARIN ANG SWIPE (BABA = +)", "AUTOMATIC", "TOUCH CONTROLS",
                "LOCALIZATION / BOSES", "Mag-download ng localization/voiceover pack at i-import ang archive (.ZIP / .RAR / .7Z) dito o sa Settings:",
                "I-DOWNLOAD ANG WIKA (MEGA)", "I-IMPORT ANG SAVE (.ZIP, MAY BACKUP)", "OK ANG MGA FILE", "WALANG nfs.exe",
                "Pindutin sa ibaba para suriin ang GitHub", "SURIIN ANG MGA UPDATE", "Sinusuri ang GitHub Releases...", "BUKSAN ANG RELEASE",
                "MGA BUG AT KOMUNIDAD", "BUKSAN ANG GITHUB (ANDRLSHK)", "BUKSAN ANG TELEGRAM (@LSHKPORTS)", "NAKOPYA ANG LOG",
                "MAGPATULOY", "TAPOS NA", "KINUKUHA ANG DATA NG LARO", "Naghahanda...", "Mga file: %d  •  %d MB (archive %d MB)");
        putExtra("zh-CN", "更新", "反馈", "已选", "关闭",
                "HUD 与按键编辑器", "移动 / 添加 HUD 按键", "变速箱类型（仅游戏内手动挡）",
                "手动挡 — H 型 (R / N / 1–6)", "序列挡 — 按键 (− / +)", "序列挡 — 滑动 (▲ / ▼)",
                "反转滑动 (向下 = +)", "自动挡", "触控操作",
                "语言包 / 语音", "下载语言包/语音包，在此处或稍后在设置中导入压缩包 (.ZIP / .RAR / .7Z)：",
                "下载语言包 (MEGA)", "导入存档 (.ZIP, 自动备份)", "游戏文件正常", "缺少 nfs.exe",
                "点击下方检查 GitHub Releases", "检查更新", "正在检查 GitHub...", "打开版本",
                "问题反馈与社区", "打开 GITHUB (ANDRLSHK)", "打开 TELEGRAM (@LSHKPORTS)", "日志已复制",
                "继续", "完成", "正在解压游戏数据", "准备中...", "文件: %d  •  %d MB (压缩包 %d MB)");
        putExtra("zh-TW", "更新", "回饋", "已選", "關閉",
                "HUD 與按鍵編輯器", "移動 / 新增 HUD 按鍵", "變速箱類型（僅遊戲內手排）",
                "手排 — H 型 (R / N / 1–6)", "序列檔 — 按鍵 (− / +)", "序列檔 — 滑動 (▲ / ▼)",
                "反轉滑動 (向下 = +)", "自排", "觸控操作",
                "語言包 / 語音", "下載語言包/語音包，在此處或稍後在設定中匯入壓縮檔 (.ZIP / .RAR / .7Z)：",
                "下載語言包 (MEGA)", "匯入存檔 (.ZIP, 自動備份)", "遊戲檔案正常", "缺少 nfs.exe",
                "點擊下方檢查 GitHub Releases", "檢查更新", "正在檢查 GitHub...", "開啟版本",
                "問題回報與社群", "開啟 GITHUB (ANDRLSHK)", "開啟 TELEGRAM (@LSHKPORTS)", "日誌已複製",
                "繼續", "完成", "正在解壓遊戲資料", "準備中...", "檔案: %d  •  %d MB (壓縮檔 %d MB)");
        putExtra("ar", "التحديثات", "التواصل", "محدد", "إغلاق",
                "محرر HUD والأزرار", "تحريك / إضافة أزرار HUD", "نوع ناقل الحركة (يدوي في اللعبة فقط)",
                "يدوي — H-PATTERN (R / N / 1–6)", "تسلسلي — أزرار (− / +)", "تسلسلي — سحب (▲ / ▼)",
                "عكس السحب (أسفل = +)", "أوتوماتيك", "التحكم باللمس",
                "التعريب / الصوت", "حمّل حزمة اللغة/الصوت واستورد الأرشيف (.ZIP / .RAR / .7Z) هنا أو لاحقًا في الإعدادات:",
                "تحميل الحزمة (MEGA)", "استيراد الحفظ (.ZIP مع نسخة احتياطية)", "ملفات اللعبة جاهزة", "ملف nfs.exe مفقود",
                "اضغط أدناه للتحقق من GitHub Releases", "التحقق من التحديثات", "جارٍ فحص GitHub...", "فتح الإصدار",
                "الأخطاء والمجتمع", "فتح GITHUB (ANDRLSHK)", "فتح TELEGRAM (@LSHKPORTS)", "تم نسخ السجل",
                "متابعة", "إنهاء", "جارٍ استخراج بيانات اللعبة", "جارٍ التحضير...", "الملفات: %d  •  %d MB (الأرشيف %d MB)");
    }

    private static void putExtra(String code, String... vals) {
        String[] keys = {
                "updates", "feedback", "selected_mark", "close",
                "hud_editor", "hud_edit_btn", "gearbox_hdr",
                "gear_h", "gear_seq_btn", "gear_seq_swipe",
                "swipe_invert", "gear_auto", "touch_hdr",
                "loc_title", "loc_note",
                "loc_download", "save_import", "data_ok_toast", "data_missing_toast",
                "upd_hint", "upd_check", "upd_checking", "upd_open",
                "fb_hdr", "fb_github", "fb_telegram", "log_copied",
                "continue_btn", "finish_btn", "extract_title", "extract_prep", "extract_prog"
        };
        Map<String, String> m = DICT.get(code);
        if (m == null) { m = new HashMap<>(); DICT.put(code, m); }
        for (int i = 0; i < keys.length && i < vals.length; i++) {
            m.put(keys[i], vals[i]);
        }
    }

    static {
        String[][] fpsMap = {
                {"en","FPS COUNTER"},{"ru","СЧЁТЧИК FPS"},{"uk","ЛІЧИЛЬНИК FPS"},{"es","CONTADOR FPS"},
                {"pt-BR","CONTADOR FPS"},{"de","FPS-ZÄHLER"},{"fr","COMPTEUR FPS"},{"it","CONTATORE FPS"},
                {"pl","LICZNIK FPS"},{"tr","FPS SAYACI"},{"id","PENGHITUNG FPS"},{"vi","BỘ ĐẾM FPS"},
                {"fil","FPS COUNTER"},{"zh-CN","帧率显示"},{"zh-TW","幀率顯示"},{"ar","عداد FPS"}
        };
        for (String[] kv : fpsMap) {
            Map<String, String> m = DICT.get(kv[0]);
            if (m != null) m.put("fps_counter", kv[1]);
        }
        String[][] wizMap = {
                {"en","GAME ARCHIVE","Unpack your game archive (.TAR.ZST / .7Z / .RAR / .ZIP) into /sdcard/nfsps/ or skip if files are already there:","SELECT & EXTRACT ARCHIVE","SKIP"},
                {"ru","АРХИВ ИГРЫ","Распакуй архив с игрой (.TAR.ZST / .7Z / .RAR / .ZIP) в /sdcard/nfsps/ или пропусти, если файлы уже есть:","ВЫБРАТЬ И РАСПАКОВАТЬ АРХИВ","ПРОПУСТИТЬ"},
                {"uk","АРХІВ ГРИ","Розпакуй архів із грою (.TAR.ZST / .7Z / .RAR / .ZIP) у /sdcard/nfsps/ або пропусти, якщо файли вже є:","ВИБРАТИ Й РОЗПАКУВАТИ АРХІВ","ПРОПУСТИТИ"},
                {"es","ARCHIVO DEL JUEGO","Extrae tu archivo (.TAR.ZST / .7Z / .RAR / .ZIP) en /sdcard/nfsps/ u omite si ya está listo:","ELEGIR Y EXTRAER ARCHIVO","OMITIR"},
                {"pt-BR","ARQUIVO DO JOGO","Extraia o arquivo (.TAR.ZST / .7Z / .RAR / .ZIP) em /sdcard/nfsps/ ou pule se já estiver pronto:","ESCOLHER E EXTRAIR ARQUIVO","PULAR"},
                {"de","SPIELARCHIV","Entpacke das Spielarchiv (.TAR.ZST / .7Z / .RAR / .ZIP) nach /sdcard/nfsps/ oder überspringe:","ARCHIV WÄHLEN & ENTPACKEN","ÜBERSPRINGEN"},
                {"fr","ARCHIVE DU JEU","Extrait ton archive (.TAR.ZST / .7Z / .RAR / .ZIP) dans /sdcard/nfsps/ ou passe :","CHOISIR & EXTRAIRE ARCHIVE","PASSER"},
                {"it","ARCHIVIO DI GIOCO","Estrai l'archivio (.TAR.ZST / .7Z / .RAR / .ZIP) in /sdcard/nfsps/ o salta:","SCEGLI & ESTRAI ARCHIVIO","SALTA"},
                {"pl","ARCHIWUM GRY","Rozpakuj archiwum (.TAR.ZST / .7Z / .RAR / .ZIP) do /sdcard/nfsps/ lub pomiń:","WYBIERZ I ROZPAKUJ ARCHIWUM","POMIŃ"},
                {"tr","OYUN ARŞİVİ","Oyun arşivini (.TAR.ZST / .7Z / .RAR / .ZIP) /sdcard/nfsps/ içine çıkar veya atla:","ARŞİV SEÇ VE ÇIKAR","ATLA"},
                {"id","ARSIP GAME","Ekstrak arsip (.TAR.ZST / .7Z / .RAR / .ZIP) ke /sdcard/nfsps/ atau lewati jika sudah ada:","PILIH & EKSTRAK ARSIP","LEWATI"},
                {"vi","GÓI DỮ LIỆU GAME","Giải nén gói (.TAR.ZST / .7Z / .RAR / .ZIP) vào /sdcard/nfsps/ hoặc bỏ qua nếu đã có:","CHỌN & GIẢI NÉN GÓI","BỎ QUA"},
                {"fil","ARCHIVE NG LARO","I-extract ang archive (.TAR.ZST / .7Z / .RAR / .ZIP) sa /sdcard/nfsps/ o laktawan kung nandiyan na:","PILIIN AT I-EXTRACT","LAKTAWAN"},
                {"zh-CN","游戏压缩包","将游戏压缩包 (.TAR.ZST / .7Z / .RAR / .ZIP) 解压到 /sdcard/nfsps/，如已存在可跳过：","选择并解压压缩包","跳过"},
                {"zh-TW","遊戲壓縮檔","將遊戲壓縮檔 (.TAR.ZST / .7Z / .RAR / .ZIP) 解壓至 /sdcard/nfsps/，若已存在可略過：","選擇並解壓壓縮檔","略過"},
                {"ar","أرشيف اللعبة","استخرج الأرشيف (.TAR.ZST / .7Z / .RAR / .ZIP) إلى /sdcard/nfsps/ أو تخطَّ إن كانت الملفات موجودة:","اختر واستخرج الأرشيف","تخطي"}
        };
        for (String[] kv : wizMap) {
            Map<String, String> m = DICT.get(kv[0]);
            if (m != null) {
                m.put("arc_title", kv[1]);
                m.put("arc_note", kv[2]);
                m.put("arc_pick", kv[3]);
                m.put("skip_btn", kv[4]);
            }
        }
    }

    private static void put(String code, String... vals) {
        String[] keys = {
                "title", "play", "graphics", "language", "controls", "audio", "files", "logs", "exit",
                "hint_sel", "hint_back", "hint_launch", "drv_hdr", "drv_import",
                "ui_lang", "game_lang", "loc_import",
                "drv_sys", "drv_turnip", "bindless", "fp16",
                "mblur", "prepass", "fglive", "passts",
                "opacity", "scale", "vibrate", "volume",
                "rescan", "backup", "copy_log", "grant",
                "data_ok", "data_miss", "perm_ok", "perm_no", "on", "off", "active"
        };
        Map<String, String> m = new HashMap<>();
        for (int i = 0; i < keys.length && i < vals.length; i++) {
            m.put(keys[i], vals[i]);
        }
        DICT.put(code, m);
    }

    private String cur = "en";

    public LauncherI18n(String savedCode) {
        setLanguage(savedCode != null && !savedCode.isEmpty() ? savedCode : detectSystemLang());
    }

    public static String detectSystemLang() {
        Locale loc = Locale.getDefault();
        String lang = loc.getLanguage() != null ? loc.getLanguage().toLowerCase(Locale.US) : "en";
        String ctry = loc.getCountry() != null ? loc.getCountry().toUpperCase(Locale.US) : "";
        if ("pt".equals(lang)) return "pt-BR";
        if ("zh".equals(lang)) {
            if ("TW".equals(ctry) || "HK".equals(ctry) || "MO".equals(ctry)) return "zh-TW";
            return "zh-CN";
        }
        if ("in".equals(lang)) return "id";
        if ("tl".equals(lang)) return "fil";
        for (LangItem it : LANGUAGES) {
            if (it.code.equalsIgnoreCase(lang)) return it.code;
        }
        return "en";
    }

    public void setLanguage(String code) {
        for (LangItem it : LANGUAGES) {
            if (it.code.equalsIgnoreCase(code)) {
                cur = it.code;
                return;
            }
        }
        cur = "en";
    }

    public String getLanguage() {
        return cur;
    }

    public boolean isRtl() {
        return "ar".equalsIgnoreCase(cur);
    }

    public String t(String key) {
        Map<String, String> m = DICT.get(cur);
        if (m != null && m.containsKey(key)) return m.get(key);
        Map<String, String> en = DICT.get("en");
        if (en != null && en.containsKey(key)) return en.get(key);
        return key;
    }

    public static String langDisplayName(String code) {
        for (LangItem it : LANGUAGES) {
            if (it.code.equalsIgnoreCase(code)) return it.nativeName;
        }
        return code;
    }

    public static String gameLangDisplayName(String code) {
        for (LangItem it : GAME_LANGS) {
            if (it.code.equalsIgnoreCase(code)) return it.nativeName;
        }
        return code;
    }
}
