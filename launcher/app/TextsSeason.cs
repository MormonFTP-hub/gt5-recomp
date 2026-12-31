// The words of the racing career's window (Season.cs), of the championship maker's (CupMaker.cs) and of the licence maker's (LicenceMaker.cs).
// The languages stand in the order of Texts.cs: English, Chinese, Spanish, Brazilian Portuguese, French, Italian, German, Russian.
using System.Collections.Generic;

namespace Gt5Launcher
{
    static partial class T
    {
        static readonly Dictionary<string, string[]> Racing = new Dictionary<string, string[]>
        {
            // The start.
            { "ssn.begin.t", new[] { "An old car and a first season", "一辆旧车，第一个赛季", "Un coche viejo y una primera temporada", "Um carro velho e a primeira temporada", "Une vieille voiture et une première saison", "Un'auto vecchia e la prima stagione", "Ein altes Auto und eine erste Saison", "Старая машина и первый сезон" } },
            { "ssn.begin.u", new[] { "You have {0} and eleven rivals. Win money, sign for a team, move up to prototypes.", "你有 {0} 和十一名对手。赢取奖金，加入车队，一路升到原型车。", "Tienes {0} y once rivales. Gana dinero, ficha por un equipo y llega a los prototipos.", "Você tem {0} e onze rivais. Ganhe dinheiro, entre numa equipe e chegue aos protótipos.", "Vous avez {0} et onze rivaux. Gagnez de l'argent, signez dans une équipe, montez jusqu'aux prototypes.", "Hai {0} e undici rivali. Guadagna, firma per un team e sali fino ai prototipi.", "Du hast {0} und elf Rivalen. Verdiene Geld, unterschreibe bei einem Team, steig auf bis zu den Prototypen.", "У вас {0} и одиннадцать соперников. Зарабатывайте, подписывайте контракты, дойдите до прототипов." } },
            { "ssn.first", new[] { "Your first car", "你的第一辆车", "Tu primer coche", "Seu primeiro carro", "Votre première voiture", "La tua prima auto", "Dein erstes Auto", "Ваша первая машина" } },
            { "ssn.begin", new[] { "Start with this one", "用这辆开始", "Empezar con este", "Começar com este", "Commencer avec elle", "Inizia con questa", "Mit diesem beginnen", "Начать с этой" } },
            { "ssn.apart", new[] { "GT Mode stays as it is: its own money, its own cars.", "GT 模式保持不变：资金和车辆互不影响。", "El modo GT sigue igual: su dinero y sus coches son aparte.", "O modo GT continua igual: dinheiro e carros são separados.", "Le mode GT reste comme il est : argent et voitures sont à part.", "La modalità GT resta com'è: soldi e auto sono separati.", "Der GT-Modus bleibt, wie er ist: Geld und Autos sind getrennt.", "Режим GT не меняется: деньги и машины там свои." } },

            // The next race.
            { "ssn.season", new[] { "Season {0}", "第 {0} 赛季", "Temporada {0}", "Temporada {0}", "Saison {0}", "Stagione {0}", "Saison {0}", "Сезон {0}" } },
            { "ssn.dusk", new[] { "Into the evening", "直到傍晚", "Hasta el anochecer", "Até anoitecer", "Jusqu'au soir", "Fino a sera", "Bis in den Abend", "До вечера" } },
            { "ssn.guest", new[] { "Guest race", "客串比赛", "Carrera como invitado", "Corrida como convidado", "Course en invité", "Gara da ospite", "Gastrennen", "Гостевая гонка" } },
            { "ssn.guestof", new[] { "as a guest of {0}", "代表 {0} 客串", "invitado por {0}", "convidado por {0}", "invité par {0}", "ospite di {0}", "als Gast von {0}", "в гостях у {0}" } },
            { "ssn.start", new[] { "On the grid", "发车位", "En parrilla", "No grid", "Sur la grille", "In griglia", "Startplatz", "На старте" } },
            { "ssn.costs", new[] { "Costs", "开销", "Gastos", "Custos", "Frais", "Spese", "Kosten", "Расходы" } },
            { "ssn.drive", new[] { "Drive", "上场", "Correr", "Correr", "Courir", "Corri", "Fahren", "На старт" } },
            { "ssn.ready", new[] { "The race is ready in the game", "比赛已在游戏中就绪", "La carrera está lista en el juego", "A corrida está pronta no jogo", "La course est prête dans le jeu", "La gara è pronta nel gioco", "Das Rennen steht im Spiel bereit", "Гонка ждёт в игре" } },
            { "ssn.skip", new[] { "Sit this one out", "跳过这场", "Saltarse esta carrera", "Ficar fora desta", "Passer cette course", "Salta questa gara", "Dieses Rennen auslassen", "Пропустить гонку" } },
            { "ssn.skip.t", new[] { "The others race without you. You get no points.", "其他人照常比赛，你没有积分。", "Los demás corren sin ti. No sumas puntos.", "Os outros correm sem você. Você não marca pontos.", "Les autres courent sans vous. Pas de points pour vous.", "Gli altri corrono senza di te. Niente punti.", "Die anderen fahren ohne dich. Du bekommst keine Punkte.", "Остальные едут без вас. Очков не будет." } },
            { "ssn.duel", new[] { "{0} : {1} between you", "你们之间 {0} : {1}", "{0} : {1} entre vosotros", "{0} : {1} entre vocês", "{0} : {1} entre vous", "{0} : {1} tra voi", "{0} : {1} zwischen euch", "{0} : {1} между вами" } },

            { "ssn.decides", new[] { "The title is decided here", "冠军在此决出", "Aquí se decide el título", "O título se decide aqui", "Le titre se joue ici", "Qui si decide il titolo", "Hier fällt die Entscheidung", "Здесь решается титул" } },

            // After a race.
            { "ssn.from", new[] { "from P{0}", "从 P{0} 发车", "desde P{0}", "de P{0}", "depuis P{0}", "da P{0}", "von P{0}", "с P{0}" } },
            { "ssn.plus", new[] { "+{0} points", "+{0} 分", "+{0} puntos", "+{0} pontos", "+{0} points", "+{0} punti", "+{0} Punkte", "+{0} оч." } },
            { "ssn.points", new[] { "{0} points", "{0} 分", "{0} puntos", "{0} pontos", "{0} points", "{0} punti", "{0} Punkte", "Очки: {0}" } },
            { "ssn.bill", new[] { "The bill", "账单", "La cuenta", "A conta", "L'addition", "Il conto", "Abrechnung", "Счёт" } },
            { "ssn.wage", new[] { "Pay", "薪水", "Sueldo", "Salário", "Salaire", "Paga", "Lohn", "Зарплата" } },
            { "ssn.money", new[] { "Money", "资金", "Dinero", "Dinheiro", "Argent", "Soldi", "Geld", "Деньги" } },

            // The season.
            { "ssn.you", new[] { "You", "你", "Tú", "Você", "Vous", "Tu", "Du", "Вы" } },
            { "ssn.table", new[] { "Standings", "积分榜", "Clasificación", "Classificação", "Classement", "Classifica", "Tabelle", "Таблица" } },
            { "ssn.news", new[] { "News", "新闻", "Noticias", "Notícias", "Nouvelles", "Notizie", "Neues", "Новости" } },
            { "ssn.sponsors", new[] { "Sponsors", "赞助商", "Patrocinadores", "Patrocinadores", "Sponsors", "Sponsor", "Sponsoren", "Спонсоры" } },
            { "ssn.sign", new[] { "Sign", "签约", "Firmar", "Assinar", "Signer", "Firma", "Unterschreiben", "Подписать" } },
            { "ssn.no", new[] { "No thanks", "不用了", "No, gracias", "Não, obrigado", "Non merci", "No, grazie", "Nein danke", "Нет, спасибо" } },
            { "ssn.goal", new[] { "Goal: top {0}", "目标：前 {0} 名", "Objetivo: entre los {0} primeros", "Meta: entre os {0} primeiros", "Objectif : dans les {0} premiers", "Obiettivo: primi {0}", "Ziel: unter die ersten {0}", "Цель: место не ниже {0}" } },
            { "ssn.goal1", new[] { "Goal: the title", "目标：冠军", "Objetivo: el título", "Meta: o título", "Objectif : le titre", "Obiettivo: il titolo", "Ziel: der Titel", "Цель: титул" } },
            { "ssn.perrace", new[] { "Per race", "每场", "Por carrera", "Por corrida", "Par course", "A gara", "Pro Rennen", "За гонку" } },
            { "ssn.call", new[] { "{0} is calling", "{0} 来电", "Llama {0}", "{0} está ligando", "{0} vous appelle", "Chiama {0}", "{0} ruft an", "Звонит {0}" } },
            { "ssn.call.t", new[] { "Drive for us from the next race on.", "从下一场开始为我们出战。", "Corre con nosotros desde la próxima carrera.", "Corra conosco a partir da próxima corrida.", "Courez pour nous dès la prochaine course.", "Corri per noi dalla prossima gara.", "Fahr ab dem nächsten Rennen für uns.", "Выступайте за нас со следующей гонки." } },

            // The cars.
            { "ssn.garage", new[] { "Your race cars", "你的赛车", "Tus coches de carreras", "Seus carros de corrida", "Vos voitures de course", "Le tue auto da gara", "Deine Rennwagen", "Ваши гоночные машины" } },
            { "ssn.market", new[] { "Used cars", "二手车", "Coches usados", "Carros usados", "Occasions", "Usato", "Gebrauchtwagen", "Подержанные" } },
            { "ssn.buy", new[] { "Buy", "购买", "Comprar", "Comprar", "Acheter", "Compra", "Kaufen", "Купить" } },
            { "ssn.sell", new[] { "Sell", "出售", "Vender", "Vender", "Vendre", "Vendi", "Verkaufen", "Продать" } },
            { "ssn.repair", new[] { "Repair", "修理", "Reparar", "Reparar", "Réparer", "Ripara", "Reparieren", "Починить" } },
            { "ssn.ride", new[] { "Race this one", "用这辆参赛", "Correr con este", "Correr com este", "Courir avec elle", "Corri con questa", "Mit diesem fahren", "Ехать на этой" } },
            { "ssn.driven", new[] { "In the next race", "下一场使用", "En la próxima carrera", "Na próxima corrida", "Pour la prochaine course", "Nella prossima gara", "Im nächsten Rennen", "В следующей гонке" } },
            { "ssn.cond", new[] { "Condition", "车况", "Estado", "Estado", "État", "Stato", "Zustand", "Состояние" } },
            { "ssn.again", new[] { "It was yours once", "曾是你的车", "Ya fue tuyo", "Já foi seu", "Elle a été à vous", "Era tua", "War schon mal deins", "Когда-то была вашей" } },

            // The end of a season.
            { "ssn.champion", new[] { "Champion", "冠军", "Campeón", "Campeão", "Champion", "Campione", "Meister", "Чемпион" } },
            { "ssn.what", new[] { "Next season", "下一赛季", "La próxima temporada", "Próxima temporada", "La saison prochaine", "Prossima stagione", "Nächste Saison", "Следующий сезон" } },
            { "ssn.final", new[] { "Final standings", "最终积分榜", "Clasificación final", "Classificação final", "Classement final", "Classifica finale", "Abschlusstabelle", "Итоговая таблица" } },
            { "ssn.own", new[] { "Your own car", "自己的车", "Tu propio coche", "Seu próprio carro", "Votre propre voiture", "La tua auto", "Dein eigenes Auto", "Своя машина" } },
            { "ssn.isyours", new[] { "It is yours", "已归你所有", "Ya es tuyo", "Já é seu", "Elle est à vous", "È già tua", "Gehört dir schon", "Уже ваша" } },
            { "ssn.enter", new[] { "Enter", "报名", "Inscribirse", "Inscrever-se", "S'inscrire", "Iscriviti", "Antreten", "Участвовать" } },
            { "ssn.takes", new[] { "You take the place of {0}", "你将取代 {0}", "Ocupas el sitio de {0}", "Você fica com a vaga de {0}", "Vous prenez la place de {0}", "Prendi il posto di {0}", "Du nimmst den Platz von {0}", "Вы займёте место: {0}" } },
            { "ssn.gift", new[] { "The car of your title, for GT Mode", "夺冠赛车，可在 GT 模式使用", "El coche de tu título, para el modo GT", "O carro do seu título, para o modo GT", "La voiture de votre titre, pour le mode GT", "L'auto del tuo titolo, per la modalità GT", "Das Auto deines Titels, für den GT-Modus", "Машина вашего титула, для режима GT" } },
            { "ssn.past", new[] { "Your seasons", "历届赛季", "Tus temporadas", "Suas temporadas", "Vos saisons", "Le tue stagioni", "Deine Saisons", "Ваши сезоны" } },

            // How it is set.
            { "ssn.where", new[] { "GT Mode, A-Spec, first event: the race, then its practice", "GT 模式，A-Spec，第一个赛事：先是比赛，然后是练习", "Modo GT, A-Spec, primer evento: la carrera y luego su práctica", "Modo GT, A-Spec, primeiro evento: a corrida e depois o treino", "Mode GT, A-Spec, première épreuve : la course, puis son essai", "Modalità GT, A-Spec, primo evento: la gara, poi le prove", "GT-Modus, A-Spec, erstes Event: das Rennen, dahinter das Training", "Режим GT, A-Spec, первое событие: гонка, за ней тренировка" } },
            { "ssn.auto", new[] { "Like you", "随你调整", "Como tú", "Como você", "Comme vous", "Come te", "Wie du", "Как вы" } },
            { "ssn.easy", new[] { "Weaker", "较弱", "Débiles", "Fracos", "Faibles", "Deboli", "Schwach", "Слабые" } },
            { "ssn.normal", new[] { "Normal", "普通", "Normal", "Normal", "Normal", "Normale", "Normal", "Обычно" } },
            { "ssn.hard", new[] { "Strong", "较强", "Fuertes", "Fortes", "Forts", "Forti", "Stark", "Сильные" } },
            { "ssn.short", new[] { "Short", "短", "Corta", "Curta", "Courte", "Breve", "Kurz", "Коротко" } },
            { "ssn.long", new[] { "Long", "长", "Larga", "Longa", "Longue", "Lunga", "Lang", "Долго" } },
            { "ssn.stop", new[] { "End the career", "结束生涯", "Terminar la carrera", "Encerrar a carreira", "Arrêter la carrière", "Termina la carriera", "Karriere beenden", "Завершить карьеру" } },
            { "ssn.stop.t", new[] { "You start again with an old car. Cars you took to GT Mode stay there.", "你将从一辆旧车重新开始。已转入 GT 模式的车会保留。", "Vuelves a empezar con un coche viejo. Los coches llevados al modo GT se quedan.", "Você recomeça com um carro velho. Os carros levados ao modo GT ficam lá.", "Vous repartez avec une vieille voiture. Celles passées en mode GT y restent.", "Ricominci con un'auto vecchia. Quelle portate in modalità GT restano lì.", "Du fängst mit einem alten Auto neu an. In den GT-Modus geholte Autos bleiben dort.", "Вы начнёте заново со старой машиной. Машины, забранные в режим GT, останутся." } },

            // What can go wrong.
            { "ssn.f.money", new[] { "Not enough money", "资金不足", "No hay dinero suficiente", "Dinheiro insuficiente", "Pas assez d'argent", "Soldi insufficienti", "Nicht genug Geld", "Не хватает денег" } },
            { "ssn.f.full", new[] { "No room for another car", "没有空位停放更多车辆", "No cabe otro coche", "Não cabe outro carro", "Plus de place pour une voiture", "Non c'è posto per un'altra auto", "Kein Platz für noch ein Auto", "Нет места для машины" } },
            { "ssn.f.needed", new[] { "You need this car this season", "本赛季需要这辆车", "Necesitas este coche esta temporada", "Você precisa deste carro nesta temporada", "Cette voiture vous sert cette saison", "Quest'auto ti serve in questa stagione", "Dieses Auto brauchst du in dieser Saison", "Эта машина нужна вам в этом сезоне" } },
            { "ssn.f.class", new[] { "Not in this class", "不属于此组别", "No es de esta categoría", "Não é desta categoria", "Pas dans cette catégorie", "Non in questa categoria", "Nicht in dieser Klasse", "Не для этого класса" } },
            { "ssn.f.changed", new[] { "This has changed in the meantime", "情况已经变化", "Esto ha cambiado entretanto", "Isso mudou nesse meio-tempo", "Cela a changé entre-temps", "Nel frattempo è cambiato", "Das hat sich inzwischen geändert", "Это уже изменилось" } },

            // One that can't go on: the line, and what there is to know about it.
            { "ssn.t.newer", new[] { "This needs a newer version of GT5 Recomp", "这需要更新版本的 GT5 Recomp", "Esto necesita una versión más nueva de GT5 Recomp", "Isto precisa de uma versão mais nova do GT5 Recomp", "Il faut une version plus récente de GT5 Recomp", "Serve una versione più recente di GT5 Recomp", "Das braucht eine neuere Version von GT5 Recomp", "Нужна более новая версия GT5 Recomp" } },
            { "ssn.t.stays", new[] { "It stays as it is until then.", "在此之前会保持原样。", "Hasta entonces se queda como está.", "Até lá, fica como está.", "D'ici là, tout reste tel quel.", "Fino ad allora resta com'è.", "Bis dahin bleibt alles, wie es ist.", "До тех пор всё останется как есть." } },
            { "ssn.t.cars", new[] { "Your game doesn't have these now", "你的游戏目前没有这些", "Tu juego no los tiene ahora", "Seu jogo não tem estes agora", "Votre jeu ne les a pas en ce moment", "Il tuo gioco ora non li ha", "Das fehlt deinem Spiel gerade", "Сейчас в вашей игре этого нет" } },
            { "ssn.t.unread", new[] { "Its file is damaged", "文件已损坏", "El archivo está dañado", "O arquivo está danificado", "Son fichier est endommagé", "Il file è danneggiato", "Die Datei ist beschädigt", "Файл повреждён" } },
            { "ssn.t.kept", new[] { "A copy is kept when you end it.", "结束后会保留一份副本。", "Al terminar se guarda una copia.", "Ao encerrar, uma cópia é guardada.", "Une copie est gardée quand vous arrêtez.", "Alla fine se ne conserva una copia.", "Beim Beenden bleibt eine Kopie.", "При завершении сохранится копия." } },
            { "ssn.t.again", new[] { "Try again", "重试", "Reintentar", "Tentar de novo", "Réessayer", "Riprova", "Noch einmal versuchen", "Повторить" } },
            { "ssn.f.locked", new[] { "Another program is using a file of it. Try again in a moment.", "另一个程序正在使用其文件，请稍后重试。", "Otro programa está usando un archivo suyo. Inténtalo en un momento.", "Outro programa está usando um arquivo dele. Tente de novo em instantes.", "Un autre programme utilise un de ses fichiers. Réessayez dans un instant.", "Un altro programma sta usando un suo file. Riprova tra un attimo.", "Ein anderes Programm benutzt gerade eine Datei davon. Versuch es gleich noch einmal.", "Другая программа использует его файл. Повторите чуть позже." } },

            // The licence maker.
            { "lic.form", new[] { "Licence", "驾照", "Licencia", "Licença", "Permis", "Patente", "Lizenz", "Лицензия" } },
            { "lic.yours", new[] { "Your licences", "你的驾照", "Tus licencias", "Suas licenças", "Vos permis", "Le tue patenti", "Deine Lizenzen", "Ваши лицензии" } },
            { "lic.tests", new[] { "Tests: {0}", "测试：{0}", "Pruebas: {0}", "Provas: {0}", "Épreuves : {0}", "Prove: {0}", "Prüfungen: {0}", "Тестов: {0}" } },
            { "lic.of", new[] { "Passed: {0} of {1}", "已通过：{0}/{1}", "Superadas: {0} de {1}", "Aprovadas: {0} de {1}", "Réussies : {0} sur {1}", "Superate: {0} su {1}", "Bestanden: {0} von {1}", "Пройдено: {0} из {1}" } },
            { "lic.passed", new[] { "Passed", "已通过", "Superada", "Aprovada", "Réussi", "Superata", "Bestanden", "Пройдена" } },
            { "lic.into", new[] { "Put it in the game", "放入游戏", "Ponerla en el juego", "Colocar no jogo", "Mettre dans le jeu", "Mettila nel gioco", "Ins Spiel", "Добавить в игру" } },
            { "lic.out", new[] { "Take it out of the game", "从游戏中移除", "Quitar del juego", "Tirar do jogo", "Retirer du jeu", "Togli dal gioco", "Aus dem Spiel nehmen", "Убрать из игры" } },
            { "lic.first", new[] { "Drive these first: {0}", "请先驾驶：{0}", "Conduce antes estas: {0}", "Dirija estas primeiro: {0}", "Conduisez d'abord : {0}", "Guida prima queste: {0}", "Fahr diese zuerst: {0}", "Сначала проедьте: {0}" } },
            { "lic.filter", new[] { "GT5 licence", "GT5 驾照", "Licencia de GT5", "Licença do GT5", "Permis GT5", "Patente GT5", "GT5-Lizenz", "Лицензия GT5" } },
            { "lic.nocode", new[] { "Copy a licence code (GT5L-...) first.", "请先复制驾照代码（GT5L-...）。", "Copia antes un código de licencia (GT5L-...).", "Copie um código de licença (GT5L-...) primeiro.", "Copiez d'abord un code de permis (GT5L-...).", "Copia prima un codice di patente (GT5L-...).", "Kopiere zuerst einen Lizenz-Code (GT5L-...).", "Сначала скопируйте код лицензии (GT5L-...)." } },
            { "lic.from", new[] { "From P{0}", "第 {0} 位起步", "Desde P{0}", "De P{0}", "Depuis P{0}", "Da P{0}", "Von P{0}", "С P{0}" } },
            { "lic.behind", new[] { "{0} s behind", "晚 {0} 秒出发", "{0} s después", "{0} s atrás", "{0} s derrière", "{0} s dopo", "{0} s später", "через {0} с" } },
            { "lic.unset", new[] { "Drive it once: your time sets the medals", "先跑一次：你的时间决定奖牌", "Condúcela una vez: tu tiempo fija las medallas", "Dirija uma vez: seu tempo define as medalhas", "Conduisez-la une fois : votre temps fixe les médailles", "Guidala una volta: il tuo tempo fissa le medaglie", "Einmal fahren: deine Zeit setzt die Medaillen", "Проедьте раз: медали по вашему времени" } },
            { "lic.maker", new[] { "Its maker: {0}", "作者：{0}", "Su autor: {0}", "O autor: {0}", "Son auteur : {0}", "L'autore: {0}", "Vom Ersteller: {0}", "Автор: {0}" } },
            { "lic.best", new[] { "Your best", "你的最佳", "Lo mejor tuyo", "Seu melhor", "Votre meilleur", "Il tuo migliore", "Dein bestes Ergebnis", "Ваш лучший результат" } },
            { "lic.quicker", new[] { "Quicker than its maker", "比作者更快", "Más rápido que su autor", "Mais rápido que o autor", "Plus vite que son auteur", "Più veloce dell'autore", "Schneller als der Ersteller", "Быстрее автора" } },
            { "lic.add", new[] { "Add test", "添加测试", "Añadir prueba", "Adicionar prova", "Ajouter une épreuve", "Aggiungi prova", "Prüfung hinzufügen", "Добавить тест" } },
            { "lic.how", new[] { "Medal times", "奖牌时间", "Tiempos de medalla", "Tempos de medalha", "Temps des médailles", "Tempi delle medaglie", "Medaillenzeiten", "Время для медалей" } },
            { "lic.how.u", new[] { "Gold lies this near to the time you drove", "金牌与你成绩的接近程度", "Lo cerca que está el oro de tu tiempo", "Quão perto o ouro fica do seu tempo", "L'or est plus ou moins près de votre temps", "Quanto l'oro è vicino al tuo tempo", "So nah liegt Gold an deiner Zeit", "Насколько золото близко к вашему времени" } },
            { "lic.strict", new[] { "Strict", "严格", "Estricto", "Rigoroso", "Strict", "Severo", "Streng", "Строго" } },
            { "lic.goal", new[] { "Medals for", "奖牌依据", "Medallas por", "Medalhas por", "Médailles pour", "Medaglie per", "Medaillen für", "Медали за" } },
            { "lic.time", new[] { "A time", "时间", "Un tiempo", "Um tempo", "Un temps", "Un tempo", "Eine Zeit", "Время" } },
            { "lic.place", new[] { "A place", "名次", "Un puesto", "Uma posição", "Une place", "Un posto", "Einen Platz", "Место" } },
            { "lic.gold", new[] { "Gold up to", "金牌最低名次", "Oro hasta", "Ouro até", "Or jusqu'à", "Oro fino a", "Gold bis", "Золото до" } },
            { "lic.wait", new[] { "Their head start", "对手提前出发", "Su ventaja", "A vantagem deles", "Leur avance", "Il loro vantaggio", "Ihr Vorsprung", "Их фора" } },
            { "lic.road", new[] { "Stay on the road", "不要冲出赛道", "No salirse de la pista", "Ficar na pista", "Rester sur la piste", "Restare in pista", "Auf der Strecke bleiben", "Не вылетать с трассы" } },
            { "lic.road.u", new[] { "All four wheels off: the try doesn't count", "四轮出界：本次不算", "Las cuatro ruedas fuera: el intento no cuenta", "As quatro rodas fora: a tentativa não conta", "Les quatre roues dehors : l'essai ne compte pas", "Quattro ruote fuori: il tentativo non conta", "Alle vier Räder daneben: der Versuch zählt nicht", "Все четыре колеса вне трассы: не в счёт" } },
            { "lic.clean", new[] { "No hard hits", "不要猛烈碰撞", "Sin golpes fuertes", "Sem batidas fortes", "Pas de choc violent", "Nessun urto forte", "Keine harten Stöße", "Без сильных ударов" } },
            { "lic.clean.u", new[] { "A crash: the try doesn't count", "撞车：本次不算", "Un choque: el intento no cuenta", "Uma batida: a tentativa não conta", "Un accident : l'essai ne compte pas", "Uno scontro: il tentativo non conta", "Ein Unfall: der Versuch zählt nicht", "Авария: попытка не в счёт" } },
            { "lic.bare", new[] { "No driving aids", "无驾驶辅助", "Sin ayudas", "Sem ajudas", "Sans aides", "Senza aiuti", "Ohne Fahrhilfen", "Без помощи" } },
            { "lic.bare.u", new[] { "TCS, ASM and the driving line are off", "关闭 TCS、ASM 和行车线", "TCS, ASM y la trazada, desactivados", "TCS, ASM e a linha de pilotagem desligados", "TCS, ASM et la trajectoire sont coupés", "TCS, ASM e la traiettoria sono spenti", "TCS, ASM und die Ideallinie sind aus", "TCS, ASM и траектория отключены" } },
            { "lic.notest", new[] { "Add a test first.", "请先添加一个测试。", "Añade antes una prueba.", "Adicione uma prova primeiro.", "Ajoutez d'abord une épreuve.", "Aggiungi prima una prova.", "Füge zuerst eine Prüfung hinzu.", "Сначала добавьте тест." } },

            // The championship maker.
            { "cup.form", new[] { "Championship", "锦标赛", "Campeonato", "Campeonato", "Championnat", "Campionato", "Meisterschaft", "Чемпионат" } },
            { "cup.yours", new[] { "Your championships", "你的锦标赛", "Tus campeonatos", "Seus campeonatos", "Vos championnats", "I tuoi campionati", "Deine Meisterschaften", "Ваши чемпионаты" } },
            { "cup.ready", new[] { "This week", "本周", "Esta semana", "Esta semana", "Cette semaine", "Questa settimana", "Diese Woche", "На этой неделе" } },
            { "cup.car", new[] { "Your car", "你的车", "Tu coche", "Seu carro", "Votre voiture", "La tua auto", "Dein Auto", "Ваша машина" } },
            { "cup.same", new[] { "Same car", "同款车", "El mismo coche", "O mesmo carro", "La même auto", "La stessa auto", "Gleiches Auto", "Та же машина" } },
            { "cup.near", new[] { "As strong", "实力相近", "Igual de fuertes", "Igual força", "Aussi forte", "Alla pari", "Gleich stark", "Равные" } },
            { "cup.list", new[] { "Your choice", "自选", "A tu elección", "Sua escolha", "Votre choix", "A tua scelta", "Deine Wahl", "Ваш выбор" } },
            { "cup.points", new[] { "Points", "积分", "Puntos", "Pontos", "Points", "Punti", "Punkte", "Очки" } },
            { "cup.wear", new[] { "Tyre wear and fuel", "轮胎磨损和燃油", "Desgaste y combustible", "Desgaste e combustível", "Usure et carburant", "Usura e carburante", "Reifenverschleiß und Tank", "Износ шин и топливо" } },
            { "cup.start", new[] { "Start", "开始", "Empezar", "Começar", "Commencer", "Inizia", "Starten", "Начать" } },
            { "cup.again", new[] { "Drive it again", "再跑一次", "Correrlo otra vez", "Correr de novo", "Recommencer", "Corri di nuovo", "Noch einmal fahren", "Проехать ещё раз" } },
            { "cup.away", new[] { "Put it away", "收起", "Guardarlo", "Guardar", "Le ranger", "Mettilo via", "Weglegen", "Убрать" } },
            { "cup.ends", new[] { "The championship you are in ends here.", "当前的锦标赛将在此结束。", "El campeonato actual termina aquí.", "O campeonato atual termina aqui.", "Le championnat en cours s'arrête ici.", "Il campionato in corso finisce qui.", "Die laufende Meisterschaft endet hier.", "Текущий чемпионат на этом закончится." } },
            { "cup.best", new[] { "Your best place", "你的最好名次", "Tu mejor puesto", "Sua melhor posição", "Votre meilleure place", "Il tuo miglior posto", "Dein bester Platz", "Ваше лучшее место" } },
            { "cup.not", new[] { "Not in your game: {0}", "你的游戏中没有：{0}", "No está en tu juego: {0}", "Não está no seu jogo: {0}", "Absent de votre jeu : {0}", "Non è nel tuo gioco: {0}", "Nicht in deinem Spiel: {0}", "Нет в вашей игре: {0}" } },
            { "cup.where", new[] { "GT Mode, A-Spec, first event", "GT 模式，A-Spec，第一个赛事", "Modo GT, A-Spec, primer evento", "Modo GT, A-Spec, primeiro evento", "Mode GT, A-Spec, première épreuve", "Modalità GT, A-Spec, primo evento", "GT-Modus, A-Spec, erstes Event", "Режим GT, A-Spec, первое событие" } },
            { "cup.sooner", new[] { "Sooner", "提前", "Antes", "Antes", "Plus tôt", "Prima", "Früher", "Раньше" } },
            { "cup.later", new[] { "Later", "推后", "Después", "Depois", "Plus tard", "Dopo", "Später", "Позже" } },
            { "cup.filter", new[] { "GT5 championship", "GT5 锦标赛", "Campeonato de GT5", "Campeonato do GT5", "Championnat GT5", "Campionato GT5", "GT5-Meisterschaft", "Чемпионат GT5" } },
            { "cup.nocode", new[] { "Copy a championship code (GT5C-...) first.", "请先复制锦标赛代码（GT5C-...）。", "Copia antes un código de campeonato (GT5C-...).", "Copie um código de campeonato (GT5C-...) primeiro.", "Copiez d'abord un code de championnat (GT5C-...).", "Copia prima un codice di campionato (GT5C-...).", "Kopiere zuerst einen Meisterschafts-Code (GT5C-...).", "Сначала скопируйте код чемпионата (GT5C-...)." } },
            { "cup.nocar", new[] { "Choose your car first.", "请先选择你的车。", "Elige antes tu coche.", "Escolha seu carro primeiro.", "Choisissez d'abord votre voiture.", "Scegli prima la tua auto.", "Wähle zuerst dein Auto.", "Сначала выберите машину." } },
            { "cup.norace", new[] { "Add a race first.", "请先添加一场比赛。", "Añade antes una carrera.", "Adicione uma corrida primeiro.", "Ajoutez d'abord une course.", "Aggiungi prima una gara.", "Füge zuerst ein Rennen hinzu.", "Сначала добавьте гонку." } },
            { "cup.f.code", new[] { "This code has a mistake in it. Copy it again.", "代码有误，请重新复制。", "Este código tiene un error. Cópialo de nuevo.", "Este código tem um erro. Copie de novo.", "Ce code contient une erreur. Recopiez-le.", "Questo codice contiene un errore. Copialo di nuovo.", "In diesem Code ist ein Fehler. Kopiere ihn noch einmal.", "В этом коде ошибка. Скопируйте его ещё раз." } },
            { "cup.f.tracks", new[] { "Your release of the game doesn't have every track or car of it.", "你的游戏版本缺少其中的赛道或车辆。", "A tu edición del juego le falta algún circuito o coche.", "Falta alguma pista ou carro na sua edição do jogo.", "Il manque un circuit ou une voiture dans votre édition du jeu.", "Nella tua edizione del gioco manca un circuito o un'auto.", "In deiner Ausgabe des Spiels fehlt eine Strecke oder ein Auto davon.", "В вашем издании игры нет какой-то трассы или машины отсюда." } },
        };
    }
}
