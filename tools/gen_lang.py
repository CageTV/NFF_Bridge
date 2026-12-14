"""Writes lang/<code>.json for NFF Bridge (and lang/_template.json) from the tables below.
The English text of a string is its key. Machine-made translations; a community file dropped into
Data/SKSE/Plugins/NFFBridge/lang/ replaces them. Run: python tools/gen_lang.py"""
import json, os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "lang-src")
LANGS = [  # code, native name, english name
    ("de", "Deutsch", "German"), ("fr", "Français", "French"), ("es", "Español", "Spanish"),
    ("it", "Italiano", "Italian"), ("pl", "Polski", "Polish"), ("ru", "Русский", "Russian"),
    ("cs", "Čeština", "Czech"), ("ja", "日本語", "Japanese"), ("zh", "中文", "Chinese"),
]

# whole strings: English -> (de, fr, es, it, pl, ru, cs, ja, zh)
S = {
"Hands every follower of any other mod to Nether's Follower Framework, so you no longer import them by hand. An actor must stay a follower for the delay below; people NFF already manages, animals, dragons and the ones on your exclude list are left alone.": (
 "Übergibt jeden Gefolgsmann eines anderen Mods an Nether's Follower Framework, sodass du sie nicht mehr von Hand importieren musst. Ein Akteur muss für die unten eingestellte Verzögerung Gefolgsmann bleiben; Personen, die NFF schon verwaltet, Tiere, Drachen und alle auf deiner Ausschlussliste bleiben unberührt.",
 "Confie chaque compagnon d'un autre mod à Nether's Follower Framework, pour ne plus avoir à les importer à la main. Un acteur doit rester compagnon pendant le délai ci-dessous ; les personnes déjà gérées par NFF, les animaux, les dragons et ceux de votre liste d'exclusion sont laissés tranquilles.",
 "Entrega cada seguidor de cualquier otro mod a Nether's Follower Framework, para que ya no tengas que importarlos a mano. Un actor debe seguir siendo seguidor durante la espera indicada abajo; las personas que NFF ya gestiona, los animales, los dragones y los de tu lista de exclusión se dejan en paz.",
 "Affida ogni seguace di qualsiasi altro mod a Nether's Follower Framework, così non devi più importarli a mano. Un attore deve restare seguace per il ritardo indicato sotto; le persone che NFF gestisce già, gli animali, i draghi e quelli nella tua lista di esclusione vengono lasciati stare.",
 "Przekazuje każdego towarzysza z innych modów do Nether's Follower Framework, więc nie musisz ich już importować ręcznie. Postać musi pozostać towarzyszem przez opóźnienie podane poniżej; osoby już obsługiwane przez NFF, zwierzęta, smoki i te z twojej listy wykluczeń są pomijane.",
 "Передаёт каждого спутника из любого другого мода в Nether's Follower Framework, чтобы вам не приходилось импортировать их вручную. Персонаж должен оставаться спутником в течение задержки ниже; люди, которыми уже управляет NFF, животные, драконы и те, кто в вашем списке исключений, не затрагиваются.",
 "Předává každého společníka z jakéhokoli jiného modu do Nether's Follower Framework, takže je už nemusíte importovat ručně. Postava musí zůstat společníkem po dobu zpoždění uvedenou níže; lidé, které už NFF spravuje, zvířata, draci a ti z vašeho seznamu výjimek se přeskakují.",
 "他のMODのフォロワーをすべて Nether's Follower Framework に引き渡し、手動でインポートする必要をなくします。下の遅延時間の間フォロワーであり続けたキャラクターが対象です。NFFがすでに管理している人物、動物、ドラゴン、除外リストにいる人物は対象外です。",
 "把其他模组的所有追随者交给 Nether's Follower Framework，无需再手动导入。角色必须在下方设定的延迟时间内一直是追随者；NFF 已在管理的人物、动物、龙以及排除列表中的角色都会被跳过。"),
"Nether's Follower Framework (nwsFollowerFramework.esp) was not found: nothing is done.": (
 "Nether's Follower Framework (nwsFollowerFramework.esp) wurde nicht gefunden: Es passiert nichts.",
 "Nether's Follower Framework (nwsFollowerFramework.esp) est introuvable : rien n'est fait.",
 "No se encontró Nether's Follower Framework (nwsFollowerFramework.esp): no se hace nada.",
 "Nether's Follower Framework (nwsFollowerFramework.esp) non trovato: non viene fatto nulla.",
 "Nie znaleziono Nether's Follower Framework (nwsFollowerFramework.esp): nic się nie dzieje.",
 "Nether's Follower Framework (nwsFollowerFramework.esp) не найден: ничего не делается.",
 "Nether's Follower Framework (nwsFollowerFramework.esp) nebyl nalezen: nic se neděje.",
 "Nether's Follower Framework (nwsFollowerFramework.esp) が見つかりません。何も行いません。",
 "未找到 Nether's Follower Framework (nwsFollowerFramework.esp)：不执行任何操作。"),
"Import followers automatically": (
 "Gefolgsleute automatisch importieren", "Importer les compagnons automatiquement", "Importar seguidores automáticamente",
 "Importa i seguaci automaticamente", "Importuj towarzyszy automatycznie", "Импортировать спутников автоматически",
 "Importovat společníky automaticky", "フォロワーを自動でインポート", "自动导入追随者"),
"Show NFF's message when someone joins": (
 "NFFs Meldung zeigen, wenn jemand beitritt", "Afficher le message de NFF quand quelqu'un nous rejoint", "Mostrar el mensaje de NFF cuando alguien se une",
 "Mostra il messaggio di NFF quando qualcuno si unisce", "Pokaż komunikat NFF, gdy ktoś dołącza", "Показывать сообщение NFF, когда кто-то присоединяется",
 "Zobrazit zprávu NFF, když se někdo přidá", "誰かが加わったときにNFFのメッセージを表示", "有人加入时显示 NFF 的消息"),
"Seconds a follower must stay before it is imported": (
 "Sekunden, die ein Gefolgsmann bleiben muss, bevor er importiert wird", "Secondes qu'un compagnon doit rester avant d'être importé", "Segundos que un seguidor debe permanecer antes de importarse",
 "Secondi che un seguace deve restare prima di essere importato", "Sekundy, przez które towarzysz musi zostać przed importem", "Секунды, которые спутник должен пробыть до импорта",
 "Sekundy, které musí společník vydržet před importem", "インポートされるまでフォロワーが留まる秒数", "追随者在导入前必须停留的秒数"),
"Ask NFF's \"apply recommended tweak settings?\" for each new follower": (
 "Für jeden neuen Gefolgsmann NFFs Frage „empfohlene Anpassungen anwenden?“ stellen", "Poser la question de NFF « appliquer les réglages recommandés ? » pour chaque nouveau compagnon", "Hacer la pregunta de NFF «¿aplicar los ajustes recomendados?» con cada seguidor nuevo",
 "Chiedi «applicare le impostazioni consigliate?» di NFF per ogni nuovo seguace", "Zadawaj pytanie NFF „zastosować zalecane ustawienia?” dla każdego nowego towarzysza", "Задавать вопрос NFF «применить рекомендуемые настройки?» для каждого нового спутника",
 "Pokládat otázku NFF „použít doporučená nastavení?“ u každého nového společníka", "新しいフォロワーごとにNFFの「推奨設定を適用しますか?」を表示", "为每个新追随者询问 NFF 的“应用推荐的调整设置？”"),
"Dry run (only write the log, import nobody)": (
 "Probelauf (nur ins Log schreiben, niemanden importieren)", "Essai à blanc (écrire seulement le journal, n'importer personne)", "Prueba en seco (solo escribe el registro, no importa a nadie)",
 "Prova a vuoto (scrive solo il log, non importa nessuno)", "Próba (tylko zapis do logu, nikogo nie importuj)", "Пробный запуск (только запись в журнал, никого не импортировать)",
 "Zkušební běh (jen zápis do logu, nikoho neimportovat)", "ドライラン(ログのみ書き込み、誰もインポートしない)", "试运行（只写日志，不导入任何人）"),
"Spot followers that run their own follower system (Recorder, Lucien, Anna's NPCs, Inigo ...)": (
 "Gefolgsleute erkennen, die ein eigenes Gefolgssystem nutzen (Recorder, Lucien, Annas NPCs, Inigo ...)", "Repérer les compagnons qui utilisent leur propre système (Recorder, Lucien, PNJ d'Anna, Inigo ...)", "Detectar seguidores con su propio sistema de seguidores (Recorder, Lucien, PNJ de Anna, Inigo ...)",
 "Riconosci i seguaci che usano un proprio sistema (Recorder, Lucien, PNG di Anna, Inigo ...)", "Wykrywaj towarzyszy z własnym systemem towarzyszy (Recorder, Lucien, NPC Anny, Inigo ...)", "Распознавать спутников с собственной системой (Recorder, Lucien, NPC Anna, Inigo ...)",
 "Rozpoznat společníky s vlastním systémem společníků (Recorder, Lucien, NPC od Anny, Inigo ...)", "独自のフォロワーシステムを持つフォロワーを検出(Recorder、Lucien、AnnaのNPC、Inigoなど)", "识别使用自带追随者系统的追随者（Recorder、Lucien、Anna 的 NPC、Inigo 等）"),
"   leave those alone (off = import them with NFF's recommended tweaks, without asking)": (
 "   in Ruhe lassen (aus = mit NFFs empfohlenen Anpassungen importieren, ohne zu fragen)", "   les laisser tranquilles (désactivé = les importer avec les réglages recommandés de NFF, sans demander)", "   dejarlos en paz (desactivado = importarlos con los ajustes recomendados de NFF, sin preguntar)",
 "   lasciarli stare (disattivato = importarli con le impostazioni consigliate di NFF, senza chiedere)", "   zostaw ich w spokoju (wyłączone = importuj z zalecanymi ustawieniami NFF, bez pytania)", "   не трогать их (выкл. = импортировать с рекомендуемыми настройками NFF, не спрашивая)",
 "   nechat je být (vypnuto = importovat s doporučeným nastavením NFF, bez ptaní)", "   そのままにする(オフ = NFFの推奨設定で確認なしにインポート)", "   不处理它们（关闭 = 用 NFF 的推荐设置直接导入，不询问）"),
"   put their Aggression / Assistance / Confidence / Morality back after the import": (
 "   Aggression / Assistance / Confidence / Morality nach dem Import zurücksetzen", "   remettre leur Agressivité / Assistance / Confiance / Moralité après l'import", "   restaurar su Agresión / Asistencia / Confianza / Moralidad tras la importación",
 "   ripristinare Aggressività / Assistenza / Fiducia / Moralità dopo l'importazione", "   przywróć ich Agresję / Pomoc / Pewność siebie / Moralność po imporcie", "   вернуть их Агрессию / Помощь / Уверенность / Мораль после импорта",
 "   po importu vrátit jejich Agresi / Pomoc / Sebevědomí / Morálku", "   インポート後に攻撃性/援助/自信/モラルを元に戻す", "   导入后恢复其攻击性 / 协助 / 自信 / 道德"),
"Exclude list: edit excludePlugins / excludeNames in Data/SKSE/Plugins/NFFBridge/config.json. Switches here act at once.": (
 "Ausschlussliste: excludePlugins / excludeNames in Data/SKSE/Plugins/NFFBridge/config.json bearbeiten. Schalter hier wirken sofort.", "Liste d'exclusion : modifiez excludePlugins / excludeNames dans Data/SKSE/Plugins/NFFBridge/config.json. Les options ici agissent immédiatement.", "Lista de exclusión: edita excludePlugins / excludeNames en Data/SKSE/Plugins/NFFBridge/config.json. Los interruptores de aquí actúan al instante.",
 "Elenco di esclusione: modifica excludePlugins / excludeNames in Data/SKSE/Plugins/NFFBridge/config.json. Gli interruttori qui agiscono subito.", "Lista wykluczeń: edytuj excludePlugins / excludeNames w Data/SKSE/Plugins/NFFBridge/config.json. Przełączniki tutaj działają od razu.", "Список исключений: правьте excludePlugins / excludeNames в Data/SKSE/Plugins/NFFBridge/config.json. Переключатели здесь действуют сразу.",
 "Seznam výjimek: upravte excludePlugins / excludeNames v Data/SKSE/Plugins/NFFBridge/config.json. Přepínače zde působí okamžitě.", "除外リスト: Data/SKSE/Plugins/NFFBridge/config.json の excludePlugins / excludeNames を編集してください。ここのスイッチは即座に反映されます。", "排除列表：请编辑 Data/SKSE/Plugins/NFFBridge/config.json 中的 excludePlugins / excludeNames。这里的开关立即生效。"),
"Followers near you": (
 "Gefolgsleute in deiner Nähe", "Compagnons près de vous", "Seguidores cerca de ti", "Seguaci vicino a te", "Towarzysze w pobliżu", "Спутники рядом с вами", "Společníci poblíž", "近くのフォロワー", "你附近的追随者"),
"No follower is near you.": (
 "Kein Gefolgsmann in deiner Nähe.", "Aucun compagnon près de vous.", "Ningún seguidor cerca de ti.", "Nessun seguace vicino a te.", "Żaden towarzysz nie jest w pobliżu.", "Рядом с вами нет спутников.", "Nikdo ze společníků není poblíž.", "近くにフォロワーはいません。", "你附近没有追随者。"),
"Follower": ("Gefolgsmann", "Compagnon", "Seguidor", "Seguace", "Towarzysz", "Спутник", "Společník", "フォロワー", "追随者"),
"Mod": ("Mod", "Mod", "Mod", "Mod", "Mod", "Мод", "Mod", "MOD", "模组"),
"State": ("Status", "État", "Estado", "Stato", "Stan", "Состояние", "Stav", "状態", "状态"),
"Ignore token for followers with their own system": (
 "Ignorier-Token für Gefolgsleute mit eigenem System", "Jeton d'exclusion pour les compagnons avec leur propre système", "Ficha de exclusión para seguidores con sistema propio",
 "Gettone di esclusione per i seguaci con un sistema proprio", "Token ignorowania dla towarzyszy z własnym systemem", "Токен игнорирования для спутников с собственной системой",
 "Ignorovací token pro společníky s vlastním systémem", "独自システムを持つフォロワー向けの無視トークン", "为自带系统的追随者提供的忽略令牌"),
"Followers such as Inigo, Lucien, Recorder or Auri run their own follower system and break when NFF takes them over. NFF leaves alone anyone who carries its \"ignore token\" item. The NPCs on the list below get that token: it is added to the NPC's base inventory at every game start (never stored in your save) and is taken away again when you switch the NPC or this whole option off. NFF's import dialogue and this mod's own watcher then skip them.": (
 "Gefolgsleute wie Inigo, Lucien, Recorder oder Auri nutzen ein eigenes Gefolgssystem und gehen kaputt, wenn NFF sie übernimmt. NFF lässt jeden in Ruhe, der seinen „Ignorier-Token“-Gegenstand trägt. Die NPCs in der Liste unten bekommen diesen Token: Er wird bei jedem Spielstart dem Basisinventar des NPCs hinzugefügt (nie im Spielstand gespeichert) und wieder entfernt, wenn du den NPC oder diese ganze Option ausschaltest. NFFs Importdialog und der Beobachter dieses Mods überspringen sie dann.",
 "Des compagnons comme Inigo, Lucien, Recorder ou Auri utilisent leur propre système et cessent de fonctionner quand NFF les prend en charge. NFF laisse tranquille quiconque porte son objet « jeton d'exclusion ». Les PNJ de la liste ci-dessous reçoivent ce jeton : il est ajouté à l'inventaire de base du PNJ à chaque démarrage (jamais enregistré dans votre sauvegarde) et retiré quand vous désactivez le PNJ ou toute cette option. Le dialogue d'import de NFF et le surveillant de ce mod les ignorent alors.",
 "Seguidores como Inigo, Lucien, Recorder o Auri usan su propio sistema y se rompen cuando NFF los toma. NFF deja en paz a quien lleve su objeto «ficha de exclusión». Los PNJ de la lista de abajo reciben esa ficha: se añade al inventario base del PNJ en cada inicio del juego (nunca se guarda en tu partida) y se quita al desactivar el PNJ o toda esta opción. El diálogo de importación de NFF y el vigilante de este mod los omiten entonces.",
 "Seguaci come Inigo, Lucien, Recorder o Auri usano un sistema proprio e smettono di funzionare quando NFF li prende in carico. NFF lascia stare chi porta il suo oggetto «gettone di esclusione». Gli NPC nell'elenco qui sotto ricevono quel gettone: viene aggiunto all'inventario base dell'NPC a ogni avvio del gioco (mai salvato nel tuo salvataggio) e viene rimosso quando disattivi l'NPC o l'intera opzione. Il dialogo di importazione di NFF e l'osservatore di questo mod li saltano.",
 "Towarzysze tacy jak Inigo, Lucien, Recorder czy Auri mają własny system i psują się, gdy przejmie ich NFF. NFF pomija każdego, kto nosi jego przedmiot „token ignorowania”. NPC z listy poniżej dostają ten token: jest dodawany do podstawowego ekwipunku NPC przy każdym starcie gry (nigdy nie zapisuje się w twoim zapisie) i usuwany, gdy wyłączysz NPC lub całą opcję. Dialog importu NFF i obserwator tego modu pomijają ich wtedy.",
 "Спутники вроде Inigo, Lucien, Recorder или Auri используют собственную систему и ломаются, когда их берёт под управление NFF. NFF не трогает тех, у кого есть его предмет «токен игнорирования». NPC из списка ниже получают этот токен: он добавляется в базовый инвентарь NPC при каждом запуске игры (в сохранение не записывается) и убирается, когда вы выключаете NPC или всю опцию. Диалог импорта NFF и наблюдатель этого мода их пропускают.",
 "Společníci jako Inigo, Lucien, Recorder nebo Auri mají vlastní systém a rozbijí se, když je převezme NFF. NFF nechává na pokoji každého, kdo nese jeho předmět „ignorovací token“. NPC ze seznamu níže tento token dostanou: přidá se do základního inventáře NPC při každém startu hry (nikdy se neukládá do vaší pozice) a odebere se, když NPC nebo celou volbu vypnete. Importní dialog NFF i hlídač tohoto modu je pak přeskočí.",
 "Inigo、Lucien、Recorder、Auri のように独自のフォロワーシステムを持つフォロワーは、NFFが引き継ぐと動作が壊れます。NFFは「無視トークン」アイテムを持つ人物には手を出しません。下のリストのNPCにはそのトークンが与えられます。トークンはゲーム開始のたびにNPCの基本インベントリへ追加され(セーブには保存されません)、NPCまたはこのオプション全体をオフにすると取り除かれます。NFFのインポート会話とこのMODの監視は、そのNPCをスキップします。",
 "Inigo、Lucien、Recorder、Auri 等自带追随者系统的角色，被 NFF 接管后会出问题。NFF 不会处理携带其“忽略令牌”物品的角色。下方列表中的 NPC 会获得该令牌：每次启动游戏时加入 NPC 的基础物品栏（不会存入你的存档），关闭该 NPC 或整个选项时会再移除。NFF 的导入对话和本模组自己的监视都会跳过他们。"),
"Give the ignore token to the NPCs on the list": (
 "Den Ignorier-Token an die NPCs der Liste geben", "Donner le jeton d'exclusion aux PNJ de la liste", "Dar la ficha de exclusión a los PNJ de la lista", "Dai il gettone di esclusione agli NPC dell'elenco", "Daj token ignorowania NPC z listy", "Выдавать токен игнорирования NPC из списка", "Dát ignorovací token NPC ze seznamu", "リストのNPCに無視トークンを与える", "给列表中的 NPC 发放忽略令牌"),
"   learn new ones: a follower that runs its own system is added to your list when it is spotted (see the Overview page)": (
 "   Neue lernen: Ein Gefolgsmann mit eigenem System wird bei Entdeckung deiner Liste hinzugefügt (siehe Seite Übersicht)", "   apprendre les nouveaux : un compagnon avec son propre système est ajouté à votre liste dès qu'il est repéré (voir la page Aperçu)", "   aprender nuevos: un seguidor con sistema propio se añade a tu lista al detectarlo (ver la página Resumen)",
 "   impara i nuovi: un seguace con sistema proprio viene aggiunto al tuo elenco quando viene rilevato (vedi la pagina Panoramica)", "   ucz się nowych: towarzysz z własnym systemem jest dodawany do twojej listy po wykryciu (zobacz stronę Przegląd)", "   запоминать новых: спутник с собственной системой добавляется в ваш список, когда его заметят (см. страницу «Обзор»)",
 "   učit se nové: společník s vlastním systémem se po zjištění přidá do vašeho seznamu (viz stránka Přehled)", "   新しいものを学習: 独自システムのフォロワーが検出されると自分のリストに追加(概要ページ参照)", "   自动学习：发现自带系统的追随者时将其加入你的列表（见“概览”页）"),
"Lists: Data/SKSE/Plugins/NFFBridge/autotoken.json (made by the scanner, replaced on regeneration) and autotoken_user.json (yours, never overwritten).": (
 "Listen: Data/SKSE/Plugins/NFFBridge/autotoken.json (vom Scanner erzeugt, bei Neuerzeugung ersetzt) und autotoken_user.json (deine, wird nie überschrieben).", "Listes : Data/SKSE/Plugins/NFFBridge/autotoken.json (créée par le scanner, remplacée à la régénération) et autotoken_user.json (la vôtre, jamais écrasée).", "Listas: Data/SKSE/Plugins/NFFBridge/autotoken.json (creada por el escáner, se reemplaza al regenerarla) y autotoken_user.json (la tuya, nunca se sobrescribe).",
 "Elenchi: Data/SKSE/Plugins/NFFBridge/autotoken.json (creato dallo scanner, sostituito alla rigenerazione) e autotoken_user.json (il tuo, mai sovrascritto).", "Listy: Data/SKSE/Plugins/NFFBridge/autotoken.json (tworzona przez skaner, zastępowana przy ponownym generowaniu) i autotoken_user.json (twoja, nigdy nie nadpisywana).", "Списки: Data/SKSE/Plugins/NFFBridge/autotoken.json (создаётся сканером, заменяется при повторной генерации) и autotoken_user.json (ваш, никогда не перезаписывается).",
 "Seznamy: Data/SKSE/Plugins/NFFBridge/autotoken.json (vytváří skener, při opětovném vytvoření se nahradí) a autotoken_user.json (váš, nikdy se nepřepíše).", "リスト: Data/SKSE/Plugins/NFFBridge/autotoken.json(スキャナーが作成、再生成時に置き換え)と autotoken_user.json(あなた用、上書きされません)。", "列表：Data/SKSE/Plugins/NFFBridge/autotoken.json（由扫描器生成，重新生成时会被替换）和 autotoken_user.json（你的，永不覆盖）。"),
"Add an NPC": ("NPC hinzufügen", "Ajouter un PNJ", "Añadir un PNJ", "Aggiungi un NPC", "Dodaj NPC", "Добавить NPC", "Přidat NPC", "NPCを追加", "添加 NPC"),
"Add {} ({}) - the last NPC your crosshair was on": (
 "{} ({}) hinzufügen – der letzte NPC unter deinem Fadenkreuz", "Ajouter {} ({}) - le dernier PNJ visé par votre réticule", "Añadir {} ({}): el último PNJ al que apuntó tu mira", "Aggiungi {} ({}) - l'ultimo NPC inquadrato dal mirino", "Dodaj {} ({}) - ostatni NPC pod twoim celownikiem", "Добавить {} ({}) — последний NPC под вашим прицелом", "Přidat {} ({}) – poslední NPC pod vaším zaměřovačem", "{} ({}) を追加 - 最後に照準を合わせたNPC", "添加 {} ({}) —— 准星最后指向的 NPC"),
"%s is already on the list (the last NPC your crosshair was on).": (
 "%s steht schon in der Liste (der letzte NPC unter deinem Fadenkreuz).", "%s est déjà dans la liste (le dernier PNJ visé par votre réticule).", "%s ya está en la lista (el último PNJ al que apuntó tu mira).", "%s è già nell'elenco (l'ultimo NPC inquadrato dal mirino).", "%s jest już na liście (ostatni NPC pod twoim celownikiem).", "%s уже в списке (последний NPC под вашим прицелом).", "%s už je v seznamu (poslední NPC pod vaším zaměřovačem).", "%s はすでにリストにあります(最後に照準を合わせたNPC)。", "%s 已在列表中（准星最后指向的 NPC）。"),
"Point your crosshair at an NPC, then open this page: the button to add that NPC shows up here.": (
 "Richte dein Fadenkreuz auf einen NPC und öffne dann diese Seite: Die Schaltfläche zum Hinzufügen erscheint hier.", "Visez un PNJ avec votre réticule, puis ouvrez cette page : le bouton pour l'ajouter apparaît ici.", "Apunta con la mira a un PNJ y abre esta página: aquí aparece el botón para añadirlo.", "Inquadra un NPC con il mirino e poi apri questa pagina: qui compare il pulsante per aggiungerlo.", "Skieruj celownik na NPC, a potem otwórz tę stronę: pojawi się tu przycisk dodawania.", "Наведите прицел на NPC, затем откройте эту страницу: здесь появится кнопка добавления.", "Zaměřte NPC a otevřete tuto stránku: zde se objeví tlačítko pro přidání.", "NPCに照準を合わせてからこのページを開くと、追加ボタンがここに表示されます。", "用准星对准一个 NPC，然后打开本页：添加该 NPC 的按钮会出现在这里。"),
"Add {} ({}) - a follower near you": (
 "{} ({}) hinzufügen – ein Gefolgsmann in deiner Nähe", "Ajouter {} ({}) - un compagnon près de vous", "Añadir {} ({}): un seguidor cerca de ti", "Aggiungi {} ({}) - un seguace vicino a te", "Dodaj {} ({}) - towarzysz w pobliżu", "Добавить {} ({}) — спутник рядом с вами", "Přidat {} ({}) – společník poblíž", "{} ({}) を追加 - 近くのフォロワー", "添加 {} ({}) —— 你附近的追随者"),
"Every follower near you is already on the list.": (
 "Alle Gefolgsleute in deiner Nähe stehen schon in der Liste.", "Tous les compagnons près de vous sont déjà dans la liste.", "Todos los seguidores cercanos ya están en la lista.", "Tutti i seguaci vicini a te sono già nell'elenco.", "Wszyscy towarzysze w pobliżu są już na liście.", "Все спутники рядом с вами уже в списке.", "Všichni společníci poblíž už jsou v seznamu.", "近くのフォロワーはすべてリストに入っています。", "你附近的所有追随者都已在列表中。"),
"plugin, e.g. Inigo.esp": ("Plugin, z. B. Inigo.esp", "plugin, p. ex. Inigo.esp", "plugin, p. ej. Inigo.esp", "plugin, es. Inigo.esp", "plugin, np. Inigo.esp", "плагин, напр. Inigo.esp", "plugin, např. Inigo.esp", "プラグイン(例: Inigo.esp)", "插件，如 Inigo.esp"),
"FormID, e.g. 000D62": ("FormID, z. B. 000D62", "FormID, p. ex. 000D62", "FormID, p. ej. 000D62", "FormID, es. 000D62", "FormID, np. 000D62", "FormID, напр. 000D62", "FormID, např. 000D62", "FormID(例: 000D62)", "FormID，如 000D62"),
"name (optional)": ("Name (optional)", "nom (facultatif)", "nombre (opcional)", "nome (facoltativo)", "nazwa (opcjonalnie)", "имя (необязательно)", "jméno (volitelné)", "名前(任意)", "名称（可选）"),
"Add by plugin + FormID": ("Per Plugin + FormID hinzufügen", "Ajouter par plugin + FormID", "Añadir por plugin + FormID", "Aggiungi per plugin + FormID", "Dodaj według pluginu + FormID", "Добавить по плагину + FormID", "Přidat podle pluginu + FormID", "プラグイン+FormIDで追加", "按插件 + FormID 添加"),
"Type the plugin file name and the FormID (hex, without the load-order byte).": (
 "Gib den Plugin-Dateinamen und die FormID ein (hexadezimal, ohne das Ladereihenfolge-Byte).", "Saisissez le nom du fichier plugin et le FormID (hexadécimal, sans l'octet d'ordre de chargement).", "Escribe el nombre del archivo del plugin y el FormID (hexadecimal, sin el byte del orden de carga).", "Digita il nome del file del plugin e il FormID (esadecimale, senza il byte dell'ordine di caricamento).", "Wpisz nazwę pliku pluginu i FormID (szesnastkowo, bez bajtu kolejności ładowania).", "Введите имя файла плагина и FormID (в hex, без байта порядка загрузки).", "Zadejte název souboru pluginu a FormID (hexadecimálně, bez bajtu pořadí načítání).", "プラグインのファイル名とFormID(16進数、ロード順バイトなし)を入力してください。", "请输入插件文件名和 FormID（十六进制，不含加载顺序字节）。"),
"Added.": ("Hinzugefügt.", "Ajouté.", "Añadido.", "Aggiunto.", "Dodano.", "Добавлено.", "Přidáno.", "追加しました。", "已添加。"),
"That NPC is already on the list.": (
 "Dieser NPC steht schon in der Liste.", "Ce PNJ est déjà dans la liste.", "Ese PNJ ya está en la lista.", "Quell'NPC è già nell'elenco.", "Ten NPC jest już na liście.", "Этот NPC уже в списке.", "Tento NPC už je v seznamu.", "そのNPCはすでにリストにあります。", "该 NPC 已在列表中。"),
"The list": ("Die Liste", "La liste", "La lista", "L'elenco", "Lista", "Список", "Seznam", "リスト", "列表"),
"Read both files again": ("Beide Dateien neu einlesen", "Relire les deux fichiers", "Volver a leer ambos archivos", "Rileggi entrambi i file", "Wczytaj oba pliki ponownie", "Перечитать оба файла", "Znovu načíst oba soubory", "両方のファイルを再読み込み", "重新读取两个文件"),
"The list is empty. Make autotoken.json with tools/autotoken/scan_followers.py, or add NPCs above.": (
 "Die Liste ist leer. Erzeuge autotoken.json mit tools/autotoken/scan_followers.py oder füge oben NPCs hinzu.", "La liste est vide. Créez autotoken.json avec tools/autotoken/scan_followers.py, ou ajoutez des PNJ ci-dessus.", "La lista está vacía. Crea autotoken.json con tools/autotoken/scan_followers.py o añade PNJ arriba.", "L'elenco è vuoto. Crea autotoken.json con tools/autotoken/scan_followers.py oppure aggiungi NPC qui sopra.", "Lista jest pusta. Utwórz autotoken.json za pomocą tools/autotoken/scan_followers.py lub dodaj NPC powyżej.", "Список пуст. Создайте autotoken.json с помощью tools/autotoken/scan_followers.py или добавьте NPC выше.", "Seznam je prázdný. Vytvořte autotoken.json pomocí tools/autotoken/scan_followers.py nebo přidejte NPC výše.", "リストは空です。tools/autotoken/scan_followers.py で autotoken.json を作るか、上でNPCを追加してください。", "列表为空。请用 tools/autotoken/scan_followers.py 生成 autotoken.json，或在上方添加 NPC。"),
"%d entries, %d switched on, %d in plugins that are loaded.": (
 "%d Einträge, %d eingeschaltet, %d in geladenen Plugins.", "%d entrées, %d activées, %d dans des plugins chargés.", "%d entradas, %d activadas, %d en plugins cargados.", "%d voci, %d attive, %d in plugin caricati.", "%d wpisów, %d włączonych, %d we wczytanych pluginach.", "%d записей, %d включено, %d в загруженных плагинах.", "%d položek, %d zapnuto, %d v načtených pluginech.", "%d件、うち%d件がオン、%d件は読み込み済みプラグイン内。", "共 %d 项，%d 项已开启，%d 项在已加载的插件中。"),
"On": ("An", "Actif", "Activo", "Attivo", "Wł.", "Вкл.", "Zap.", "オン", "开"),
"NPC": ("NPC", "PNJ", "PNJ", "NPC", "NPC", "NPC", "NPC", "NPC", "NPC"),
"Plugin": ("Plugin", "Plugin", "Plugin", "Plugin", "Plugin", "Плагин", "Plugin", "プラグイン", "插件"),
"From": ("Herkunft", "Origine", "Origen", "Origine", "Źródło", "Источник", "Původ", "由来", "来源"),
"Every ": ("Jeder ", "Tous les ", "Todos los ", "Tutti i ", "Każdy ", "Все ", "Každý ", "すべての", "所有"),
"race ": ("Rasse ", "race ", "raza ", "razza ", "rasa ", "раса ", "rasa ", "種族 ", "种族 "),
"; only NPCs of ": ("; nur NPCs aus ", " ; seulement les PNJ de ", "; solo PNJ de ", "; solo NPC di ", "; tylko NPC z ", "; только NPC из ", "; jen NPC z ", "; 対象: ", "；仅限来自以下插件的 NPC："),
"yours: ": ("deine: ", "la vôtre : ", "tuya: ", "tua: ", "twoje: ", "ваше: ", "vaše: ", "自分: ", "你的："),
"remove": ("entfernen", "retirer", "quitar", "rimuovi", "usuń", "убрать", "odebrat", "削除", "移除"),
"Windows language": ("Windows-Sprache", "Langue de Windows", "Idioma de Windows", "Lingua di Windows", "Język Windows", "Язык Windows", "Jazyk Windows", "Windowsの言語", "Windows 语言"),
"Language": ("Sprache", "Langue", "Idioma", "Lingua", "Język", "Язык", "Jazyk", "言語", "语言"),
}


# the four NFF pages: this mod's own texts (NFF's labels come from NFF's own translation files)
S.update({
"Mirror of NFF's own menu page: the values are worked out from NFF itself. Plain on/off switches and sliders can be changed here once you allow it below; everything else (menus, buttons, options that trigger an action) still has to be changed in NFF's SkyUI menu.": (
 "Spiegel von NFFs eigener Menüseite: Die Werte werden von NFF selbst ermittelt. Einfache Ein/Aus-Schalter und Regler lassen sich hier ändern, sobald du es unten erlaubst; alles andere (Menüs, Schaltflächen, Optionen mit Aktion) muss weiter in NFFs SkyUI-Menü geändert werden.",
 "Miroir de la page de menu de NFF : les valeurs sont calculées à partir de NFF lui-même. Les interrupteurs et curseurs simples peuvent être modifiés ici une fois autorisé ci-dessous ; tout le reste (menus, boutons, options déclenchant une action) doit encore être modifié dans le menu SkyUI de NFF.",
 "Espejo de la página de menú de NFF: los valores se calculan a partir del propio NFF. Los interruptores y deslizadores simples se pueden cambiar aquí cuando lo permitas abajo; todo lo demás (menús, botones, opciones que lanzan una acción) hay que cambiarlo en el menú SkyUI de NFF.",
 "Specchio della pagina di menu di NFF: i valori sono calcolati da NFF stesso. Gli interruttori e i cursori semplici si possono cambiare qui dopo averlo consentito sotto; tutto il resto (menu, pulsanti, opzioni che avviano un'azione) va ancora cambiato nel menu SkyUI di NFF.",
 "Lustro strony menu NFF: wartości są obliczane przez sam NFF. Proste przełączniki i suwaki można tu zmieniać po zezwoleniu poniżej; wszystko inne (menu, przyciski, opcje uruchamiające akcję) trzeba nadal zmieniać w menu SkyUI NFF.",
 "Зеркало страницы меню NFF: значения вычисляются самим NFF. Простые переключатели и ползунки можно менять здесь после разрешения ниже; всё остальное (меню, кнопки, опции с действием) по-прежнему меняется в меню SkyUI NFF.",
 "Zrcadlo stránky nabídky NFF: hodnoty vypočítává sám NFF. Jednoduché přepínače a posuvníky lze zde měnit po povolení níže; vše ostatní (nabídky, tlačítka, volby spouštějící akci) je třeba stále měnit v nabídce SkyUI od NFF.",
 "NFF自身のメニューページのミラーです。値はNFF自身から算出されます。下で許可すると、単純なオン/オフスイッチとスライダーはここで変更できます。それ以外(メニュー、ボタン、動作を起こすオプション)は引き続きNFFのSkyUIメニューで変更してください。",
 "NFF 自带菜单页的镜像：数值由 NFF 本身计算得出。在下方允许后，可在此修改简单的开关和滑块；其他内容（菜单、按钮、会触发动作的选项）仍需在 NFF 的 SkyUI 菜单中修改。"),
"Allow changes from this menu (on/off switches and sliders that need no extra action)": (
 "Änderungen aus diesem Menü erlauben (Ein/Aus-Schalter und Regler ohne Zusatzaktion)", "Autoriser les modifications depuis ce menu (interrupteurs et curseurs sans action supplémentaire)", "Permitir cambios desde este menú (interruptores y deslizadores sin acción adicional)", "Consenti le modifiche da questo menu (interruttori e cursori senza azione aggiuntiva)", "Zezwól na zmiany z tego menu (przełączniki i suwaki bez dodatkowej akcji)", "Разрешить изменения из этого меню (переключатели и ползунки без дополнительного действия)", "Povolit změny z této nabídky (přepínače a posuvníky bez další akce)", "このメニューからの変更を許可(追加動作が不要なオン/オフスイッチとスライダー)", "允许从此菜单修改（无需额外动作的开关和滑块）"),
"Setting": ("Einstellung", "Réglage", "Ajuste", "Impostazione", "Ustawienie", "Параметр", "Nastavení", "設定", "设置"),
"Value": ("Wert", "Valeur", "Valor", "Valore", "Wartość", "Значение", "Hodnota", "値", "值"),
"Off": ("Aus", "Inactif", "Inactivo", "Inattivo", "Wył.", "Выкл.", "Vyp.", "オフ", "关"),
"not set": ("nicht gesetzt", "non défini", "sin asignar", "non impostato", "nie ustawiono", "не задано", "nenastaveno", "未設定", "未设置"),
"key ": ("Taste ", "touche ", "tecla ", "tasto ", "klawisz ", "клавиша ", "klávesa ", "キー ", "按键 "),
"(NFF computes this one)": ("(NFF berechnet das selbst)", "(calculé par NFF)", "(NFF lo calcula)", "(lo calcola NFF)", "(oblicza NFF)", "(вычисляет NFF)", "(vypočítává NFF)", "(NFFが算出)", "（由 NFF 计算）"),
"(shown by NFF's menu)": ("(von NFFs Menü angezeigt)", "(affiché par le menu de NFF)", "(lo muestra el menú de NFF)", "(mostrato dal menu di NFF)", "(pokazuje menu NFF)", "(показывает меню NFF)", "(zobrazuje nabídka NFF)", "(NFFのメニューが表示)", "（由 NFF 菜单显示）"),
"(object)": ("(Objekt)", "(objet)", "(objeto)", "(oggetto)", "(obiekt)", "(объект)", "(objekt)", "(オブジェクト)", "（对象）"),
"(depends on the game)": ("(hängt vom Spiel ab)", "(dépend du jeu)", "(depende del juego)", "(dipende dal gioco)", "(zależy od gry)", "(зависит от игры)", "(závisí na hře)", "(ゲームによる)", "（取决于游戏）"),
"seconds": ("Sekunden", "secondes", "segundos", "secondi", "sekund", "сек.", "sekund", "秒", "秒"),
"units": ("Einheiten", "unités", "unidades", "unità", "jednostek", "ед.", "jednotek", "ユニット", "单位"),
"gold": ("Gold", "or", "oro", "oro", "złota", "золота", "zlata", "ゴールド", "金币"),
"minutes": ("Minuten", "minutes", "minutos", "minuti", "minut", "мин.", "minut", "分", "分钟"),
"hour(s)": ("Stunde(n)", "heure(s)", "hora(s)", "ora/e", "godz.", "ч.", "hod.", "時間", "小时"),
"days": ("Tage", "jours", "días", "giorni", "dni", "дн.", "dní", "日", "天"),
"Ability Scaling": ("Fähigkeitsskalierung", "Mise à l'échelle des capacités", "Escalado de habilidades", "Scalatura delle abilità", "Skalowanie zdolności", "Масштабирование способностей", "Škálování schopností", "アビリティのスケーリング", "能力缩放"),
"Current Game Difficulty": ("Aktueller Spielschwierigkeitsgrad", "Difficulté actuelle du jeu", "Dificultad actual del juego", "Difficoltà attuale del gioco", "Aktualny poziom trudności", "Текущая сложность игры", "Aktuální obtížnost hry", "現在のゲーム難易度", "当前游戏难度"),
"Player Damage Dealt (Multiplier)": ("Verursachter Spielerschaden (Multiplikator)", "Dégâts infligés par le joueur (multiplicateur)", "Daño infligido por el jugador (multiplicador)", "Danno inflitto dal giocatore (moltiplicatore)", "Obrażenia zadawane przez gracza (mnożnik)", "Наносимый игроком урон (множитель)", "Poškození způsobené hráčem (násobitel)", "プレイヤーが与えるダメージ(倍率)", "玩家造成的伤害（倍率）"),
"Player Damage Received (Multiplier)": ("Erlittener Spielerschaden (Multiplikator)", "Dégâts subis par le joueur (multiplicateur)", "Daño recibido por el jugador (multiplicador)", "Danno subito dal giocatore (moltiplicatore)", "Obrażenia otrzymywane przez gracza (mnożnik)", "Получаемый игроком урон (множитель)", "Poškození přijaté hráčem (násobitel)", "プレイヤーが受けるダメージ(倍率)", "玩家受到的伤害（倍率）"),
})

# phrases the plugin builds into states, reasons and table cells: English part -> same order
P = {
"imported by NFF Bridge": ("von NFF Bridge importiert", "importé par NFF Bridge", "importado por NFF Bridge", "importato da NFF Bridge", "zaimportowany przez NFF Bridge", "импортирован NFF Bridge", "importován NFF Bridge", "NFF Bridgeがインポート済み", "已由 NFF Bridge 导入"),
"skipped: ": ("übersprungen: ", "ignoré : ", "omitido: ", "saltato: ", "pominięty: ", "пропущен: ", "přeskočen: ", "スキップ: ", "已跳过："),
"NFF did not take her/him (slots full or refused); left alone": ("NFF hat die Person nicht übernommen (Plätze voll oder abgelehnt); in Ruhe gelassen", "NFF ne l'a pas prise en charge (places pleines ou refus) ; laissée tranquille", "NFF no lo tomó (plazas llenas o rechazado); se deja en paz", "NFF non l'ha presa in carico (posti pieni o rifiuto); lasciata stare", "NFF jej nie przejął (brak miejsc lub odmowa); pominięta", "NFF не взял его/её (места заняты или отказ); оставлен в покое", "NFF ji nepřevzal (plno nebo odmítnuto); ponechána", "NFFが引き継ぎませんでした(枠が満杯または拒否)。そのままにします", "NFF 未接收（名额已满或被拒绝）；保持不动"),
"imported, waiting for NFF": ("importiert, wartet auf NFF", "importé, en attente de NFF", "importado, esperando a NFF", "importato, in attesa di NFF", "zaimportowany, czeka na NFF", "импортирован, ожидает NFF", "importován, čeká na NFF", "インポート済み、NFF待ち", "已导入，等待 NFF"),
"waiting: you are in combat": ("wartet: du bist im Kampf", "en attente : vous êtes en combat", "esperando: estás en combate", "in attesa: sei in combattimento", "czeka: jesteś w walce", "ожидание: вы в бою", "čeká: jste v boji", "待機中: 戦闘中です", "等待中：你正在战斗"),
"waiting (": ("wartet (", "en attente (", "esperando (", "in attesa (", "czeka (", "ожидание (", "čeká (", "待機中(", "等待中（"),
"would be imported safely (dry run)": ("würde sicher importiert (Probelauf)", "serait importé en mode sûr (essai à blanc)", "se importaría de forma segura (prueba en seco)", "verrebbe importato in modo sicuro (prova a vuoto)", "zostałby zaimportowany bezpiecznie (próba)", "был бы импортирован безопасно (пробный запуск)", "byl by importován bezpečně (zkušební běh)", "安全にインポートされます(ドライラン)", "将以安全模式导入（试运行）"),
"would be imported (dry run)": ("würde importiert (Probelauf)", "serait importé (essai à blanc)", "se importaría (prueba en seco)", "verrebbe importato (prova a vuoto)", "zostałby zaimportowany (próba)", "был бы импортирован (пробный запуск)", "byl by importován (zkušební běh)", "インポートされます(ドライラン)", "将被导入（试运行）"),
"NFF's controller is not available": ("NFFs Steuerung ist nicht verfügbar", "le contrôleur de NFF n'est pas disponible", "el controlador de NFF no está disponible", "il controller di NFF non è disponibile", "kontroler NFF jest niedostępny", "контроллер NFF недоступен", "řadič NFF není k dispozici", "NFFのコントローラーが利用できません", "NFF 的控制器不可用"),
"not a person (animal or creature)": ("keine Person (Tier oder Kreatur)", "pas une personne (animal ou créature)", "no es una persona (animal o criatura)", "non è una persona (animale o creatura)", "to nie osoba (zwierzę lub stwór)", "не человек (животное или существо)", "není osoba (zvíře nebo stvoření)", "人物ではない(動物またはクリーチャー)", "不是人物（动物或生物）"),
"already imported by NFF": ("schon von NFF importiert", "déjà importé par NFF", "ya importado por NFF", "già importato da NFF", "już zaimportowany przez NFF", "уже импортирован NFF", "už importován NFF", "NFFがインポート済み", "已由 NFF 导入"),
"already an NFF follower": ("schon ein NFF-Gefolgsmann", "déjà un compagnon NFF", "ya es seguidor de NFF", "già un seguace NFF", "już towarzysz NFF", "уже спутник NFF", "už společník NFF", "すでにNFFのフォロワー", "已是 NFF 追随者"),
"in NFF faction 212A1E": ("in NFF-Fraktion 212A1E", "dans la faction NFF 212A1E", "en la facción NFF 212A1E", "nella fazione NFF 212A1E", "we frakcji NFF 212A1E", "во фракции NFF 212A1E", "ve frakci NFF 212A1E", "NFFの派閥212A1Eに所属", "属于 NFF 阵营 212A1E"),
"in NFF's no-import faction": ("in NFFs Nicht-Importieren-Fraktion", "dans la faction « ne pas importer » de NFF", "en la facción de no importar de NFF", "nella fazione «non importare» di NFF", "we frakcji NFF „nie importuj”", "во фракции NFF «не импортировать»", "ve frakci NFF „neimportovat“", "NFFのインポート禁止派閥に所属", "属于 NFF 的禁止导入阵营"),
"carries NFF's ignore token": ("trägt NFFs Ignorier-Token", "porte le jeton d'exclusion de NFF", "lleva la ficha de exclusión de NFF", "porta il gettone di esclusione di NFF", "ma token ignorowania NFF", "несёт токен игнорирования NFF", "nese ignorovací token NFF", "NFFの無視トークンを所持", "持有 NFF 的忽略令牌"),
"in NFF's import-exclude list": ("in NFFs Import-Ausschlussliste", "dans la liste d'exclusion d'import de NFF", "en la lista de exclusión de importación de NFF", "nell'elenco di esclusione dell'importazione di NFF", "na liście wykluczeń importu NFF", "в списке исключений импорта NFF", "v seznamu výjimek importu NFF", "NFFのインポート除外リストにあり", "在 NFF 的导入排除列表中"),
"its mod is on your exclude list": ("sein Mod steht auf deiner Ausschlussliste", "son mod est dans votre liste d'exclusion", "su mod está en tu lista de exclusión", "il suo mod è nel tuo elenco di esclusione", "jego mod jest na twojej liście wykluczeń", "его мод в вашем списке исключений", "jeho mod je na vašem seznamu výjimek", "そのMODは除外リストにあります", "其模组在你的排除列表中"),
"on your exclude list": ("steht auf deiner Ausschlussliste", "dans votre liste d'exclusion", "en tu lista de exclusión", "nel tuo elenco di esclusione", "na twojej liście wykluczeń", "в вашем списке исключений", "na vašem seznamu výjimek", "除外リストにあり", "在你的排除列表中"),
"runs its own follower system (": ("nutzt ein eigenes Gefolgssystem (", "utilise son propre système de compagnon (", "usa su propio sistema de seguidor (", "usa un proprio sistema di seguace (", "ma własny system towarzysza (", "использует собственную систему спутника (", "používá vlastní systém společníka (", "独自のフォロワーシステムを使用(", "使用自带的追随者系统（"),
"); left alone as set in frameworkMode": ("); in Ruhe gelassen, wie in frameworkMode eingestellt", ") ; laissé tranquille selon frameworkMode", "); se deja en paz según frameworkMode", "); lasciato stare come impostato in frameworkMode", "); pominięty zgodnie z frameworkMode", "); оставлен в покое согласно frameworkMode", "); ponecháno podle frameworkMode", ")。frameworkModeの設定によりそのままにします", "）；按 frameworkMode 设置保持不动"),
"the player": ("der Spieler", "le joueur", "el jugador", "il giocatore", "gracz", "игрок", "hráč", "プレイヤー", "玩家"),
"dragon": ("Drache", "dragon", "dragón", "drago", "smok", "дракон", "drak", "ドラゴン", "龙"),
"dead": ("tot", "mort", "muerto", "morto", "martwy", "мёртв", "mrtvý", "死亡", "已死亡"),
"token on (": ("Token an (", "jeton actif (", "ficha activa (", "gettone attivo (", "token włączony (", "токен включён (", "token zapnut (", "トークン有効(", "令牌已开启（"),
" NPCs)": (" NPCs)", " PNJ)", " PNJ)", " NPC)", " NPC)", " NPC)", " NPC)", "体のNPC)", " 个 NPC）"),
"token on": ("Token an", "jeton actif", "ficha activa", "gettone attivo", "token włączony", "токен включён", "token zapnut", "トークン有効", "令牌已开启"),
"off (your choice)": ("aus (deine Wahl)", "désactivé (votre choix)", "desactivado (tu elección)", "disattivato (tua scelta)", "wyłączony (twój wybór)", "выкл. (ваш выбор)", "vypnuto (vaše volba)", "オフ(あなたの設定)", "已关闭（你的选择）"),
"off (the switch is off)": ("aus (der Schalter ist aus)", "désactivé (l'option générale est désactivée)", "desactivado (el interruptor está apagado)", "disattivato (l'interruttore è spento)", "wyłączony (przełącznik jest wyłączony)", "выкл. (переключатель выключен)", "vypnuto (přepínač je vypnutý)", "オフ(スイッチがオフ)", "已关闭（总开关已关闭）"),
"game data not ready": ("Spieldaten nicht bereit", "données du jeu pas prêtes", "datos del juego no listos", "dati di gioco non pronti", "dane gry nie są gotowe", "данные игры не готовы", "data hry nejsou připravena", "ゲームデータの準備ができていません", "游戏数据未就绪"),
"plugin not loaded": ("Plugin nicht geladen", "plugin non chargé", "plugin no cargado", "plugin non caricato", "plugin niewczytany", "плагин не загружен", "plugin není načten", "プラグインが読み込まれていません", "插件未加载"),
" not loaded": (" nicht geladen", " non chargé", " no cargado", " non caricato", " niewczytany", " не загружен", " není načten", " は読み込まれていません", " 未加载"),
"no NPC with that id in the plugin": ("kein NPC mit dieser ID im Plugin", "aucun PNJ avec cet identifiant dans le plugin", "ningún PNJ con ese id en el plugin", "nessun NPC con quell'id nel plugin", "brak NPC o tym id w pluginie", "в плагине нет NPC с таким id", "v pluginu není NPC s tímto id", "そのIDのNPCがプラグインにありません", "插件中没有该 ID 的 NPC"),
"no race with that id in the plugin": ("keine Rasse mit dieser ID im Plugin", "aucune race avec cet identifiant dans le plugin", "ninguna raza con ese id en el plugin", "nessuna razza con quell'id nel plugin", "brak rasy o tym id w pluginie", "в плагине нет расы с таким id", "v pluginu není rasa s tímto id", "そのIDの種族がプラグインにありません", "插件中没有该 ID 的种族"),
"race not found by its editor ID (that needs an editor-ID cache such as powerofthree's Tweaks)": ("Rasse über ihre Editor-ID nicht gefunden (dafür braucht es einen Editor-ID-Cache wie powerofthrees Tweaks)", "race introuvable par son ID d'éditeur (il faut un cache d'ID d'éditeur comme powerofthree's Tweaks)", "raza no encontrada por su ID de editor (hace falta una caché de ID de editor como powerofthree's Tweaks)", "razza non trovata tramite il suo ID editor (serve una cache di ID editor come powerofthree's Tweaks)", "nie znaleziono rasy po jej ID edytora (potrzebna pamięć podręczna ID edytora, np. powerofthree's Tweaks)", "раса не найдена по editor ID (нужен кэш editor ID, например powerofthree's Tweaks)", "rasa nenalezena podle editor ID (potřebná je cache editor ID, např. powerofthree's Tweaks)", "エディターIDで種族が見つかりません(powerofthree's Tweaksなどのエディター IDキャッシュが必要)", "按编辑器 ID 找不到种族（需要 powerofthree's Tweaks 之类的编辑器 ID 缓存）"),
"no NPC of that race": ("kein NPC dieser Rasse", "aucun PNJ de cette race", "ningún PNJ de esa raza", "nessun NPC di quella razza", "brak NPC tej rasy", "нет NPC этой расы", "žádný NPC této rasy", "その種族のNPCはいません", "没有该种族的 NPC"),
" from ": (" aus ", " de ", " de ", " da ", " z ", " из ", " z ", " / ", " 来自 "),
"hand-written seed": ("von Hand geschriebener Eintrag", "entrée écrite à la main", "entrada escrita a mano", "voce scritta a mano", "wpis ręczny", "запись вручную", "ručně psaný záznam", "手書きの初期データ", "手写条目"),
"own recruit script + follower faction": ("eigenes Rekrutierungsskript + Gefolgs-Fraktion", "script de recrutement propre + faction de compagnon", "script de reclutamiento propio + facción de seguidor", "script di reclutamento proprio + fazione seguace", "własny skrypt rekrutacji + frakcja towarzysza", "собственный скрипт найма + фракция спутника", "vlastní skript najímání + frakce společníka", "独自の勧誘スクリプト+フォロワー派閥", "自带招募脚本 + 追随者阵营"),
"own recruit script, no follower faction": ("eigenes Rekrutierungsskript, keine Gefolgs-Fraktion", "script de recrutement propre, pas de faction de compagnon", "script de reclutamiento propio, sin facción de seguidor", "script di reclutamento proprio, nessuna fazione seguace", "własny skrypt rekrutacji, brak frakcji towarzysza", "собственный скрипт найма, без фракции спутника", "vlastní skript najímání, bez frakce společníka", "独自の勧誘スクリプト、フォロワー派閥なし", "自带招募脚本，无追随者阵营"),
"other form of a flagged NPC": ("andere Form eines markierten NPCs", "autre forme d'un PNJ signalé", "otra forma de un PNJ marcado", "altra forma di un NPC segnalato", "inna forma oznaczonego NPC", "другая форма отмеченного NPC", "jiná podoba označeného NPC", "検出されたNPCの別形態", "已标记 NPC 的另一形态"),
" runs its own framework": (" nutzt ein eigenes System", " utilise son propre système", " usa su propio sistema", " usa un proprio sistema", " ma własny system", " использует собственную систему", " používá vlastní systém", " は独自のシステムを使用", " 使用自带系统"),
"Off by default: it covers every horse in the game, so switch it on only if you use A Horse's Life": ("Standardmäßig aus: Es betrifft jedes Pferd im Spiel, schalte es also nur ein, wenn du A Horse's Life nutzt", "Désactivé par défaut : cela concerne tous les chevaux du jeu, activez-le donc seulement si vous utilisez A Horse's Life", "Desactivado por defecto: afecta a todos los caballos del juego, así que actívalo solo si usas A Horse's Life", "Disattivato di default: riguarda ogni cavallo del gioco, quindi attivalo solo se usi A Horse's Life", "Domyślnie wyłączone: obejmuje każdego konia w grze, więc włącz tylko jeśli używasz A Horse's Life", "По умолчанию выключено: затрагивает каждую лошадь в игре, поэтому включайте только при использовании A Horse's Life", "Ve výchozím stavu vypnuto: týká se každého koně ve hře, zapněte jen pokud používáte A Horse's Life", "デフォルトはオフ: ゲーム内のすべての馬が対象になるため、A Horse's Lifeを使う場合のみオンにしてください", "默认关闭：它涵盖游戏中的每一匹马，只有在使用 A Horse's Life 时才开启"),
"added by you (crosshair)": ("von dir hinzugefügt (Fadenkreuz)", "ajouté par vous (réticule)", "añadido por ti (mira)", "aggiunto da te (mirino)", "dodane przez ciebie (celownik)", "добавлено вами (прицел)", "přidáno vámi (zaměřovač)", "追加者: あなた(照準)", "由你添加（准星）"),
"added by you (follower near you)": ("von dir hinzugefügt (Gefolgsmann in der Nähe)", "ajouté par vous (compagnon proche)", "añadido por ti (seguidor cercano)", "aggiunto da te (seguace vicino)", "dodane przez ciebie (towarzysz w pobliżu)", "добавлено вами (спутник рядом)", "přidáno vámi (společník poblíž)", "追加者: あなた(近くのフォロワー)", "由你添加（附近的追随者）"),
"added by you (typed)": ("von dir hinzugefügt (eingetippt)", "ajouté par vous (saisi)", "añadido por ti (escrito)", "aggiunto da te (digitato)", "dodane przez ciebie (wpisane)", "добавлено вами (введено)", "přidáno vámi (zadáno)", "追加者: あなた(入力)", "由你添加（手动输入）"),
"added by you": ("von dir hinzugefügt", "ajouté par vous", "añadido por ti", "aggiunto da te", "dodane przez ciebie", "добавлено вами", "přidáno vámi", "追加者: あなた", "由你添加"),
}

def build(idx):
    return {k: v[idx] for k, v in S.items()}, {k: v[idx] for k, v in P.items()}

if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    for k, v in list(S.items()) + list(P.items()):
        assert len(v) == len(LANGS), (k, len(v))
    for i, (code, native, english) in enumerate(LANGS):
        strings, phrases = build(i)
        doc = {"name": native, "englishName": english, "strings": strings, "phrases": phrases}
        with open(os.path.join(OUT, code + ".json"), "w", encoding="utf-8", newline="\n") as f:
            json.dump(doc, f, ensure_ascii=False, indent=1)
    tmpl = {"name": "English", "strings": {k: k for k in S}, "phrases": {k: k for k in P}}
    with open(os.path.join(OUT, "_template.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(tmpl, f, ensure_ascii=False, indent=1)
    print("wrote", len(LANGS), "languages;", len(S), "strings,", len(P), "phrases ->", OUT)
