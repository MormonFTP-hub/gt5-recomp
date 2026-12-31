"""career_season_words.py: every word of the racing career: what the drivers say, what the sponsors wish, what happened. Each text in the order of
LANGS: en, zh, es, pt-br, fr, it, de, ru. Short, plain, and so written that it fits whoever speaks and whoever is spoken to (nothing says he or
she); a number stands behind a colon or alone, so no language needs a plural of its own."""
from career_season_data import LANGS

# ---- what a driver says. when -> voice -> one or two lines. Before a race: first (never met), ahead (that driver was ahead last time), behind, streak (behind three
# times and more), title (both can still win it), last (the last race decides between you), hit (you touched last time), seat (you took that
# seat), oldcar (drives a car you sold), newteam, rain, guest (the race in another class), cold (nothing of all that). After it: beat (you were
# ahead), lost, won (you won the race), champ (you won the title), theirs (that driver did).
SAYS = {
"first": {
 "calm": [("We haven't met. Good luck.", "初次见面。祝好运。", "No nos conocemos. Suerte.", "Ainda não nos conhecemos. Boa sorte.", "On ne se connaît pas. Bonne chance.", "Non ci conosciamo. Buona fortuna.", "Wir kennen uns noch nicht. Viel Glück.", "Мы не знакомы. Удачи.")],
 "loud": [("Remember my name. It'll be above yours.", "记住我的名字，它会排在你上面。", "Apunta mi nombre. Saldrá encima del tuyo.", "Guarde meu nome. Vai ficar acima do seu.", "Retiens mon nom. Il sera au-dessus du tien.", "Ricorda il mio nome. Starà sopra il tuo.", "Merk dir meinen Namen. Er steht über deinem.", "Запомни моё имя. Оно будет выше твоего.")],
 "dry": [("New here? The brake is in the middle.", "第一次来？刹车在中间。", "¿Primera vez? El freno es el del medio.", "Primeira vez? O freio é o do meio.", "Première fois ? Le frein est au milieu.", "Prima volta? Il freno è quello in mezzo.", "Neu hier? Die Bremse ist in der Mitte.", "Впервые тут? Тормоз посередине.")],
 "warm": [("Nice to meet you. Had breakfast?", "很高兴认识你。吃早饭了吗？", "Un placer. ¿Has desayunado?", "Prazer. Já tomou café?", "Bienvenue. Tu as pris un petit-déjeuner ?", "Piacere. Hai fatto colazione?", "Schön, dich kennenzulernen. Schon gefrühstückt?", "Приятно познакомиться. Завтрак был?")],
},
"ahead": {
 "calm": [("Last time went my way. Today is new.", "上次我在你前面。今天重新来。", "La última vez fui por delante. Hoy es otro día.", "Da última vez fiquei na frente. Hoje é outro dia.", "La dernière fois, j'étais devant. Aujourd'hui, on verra.", "L'ultima volta ero davanti. Oggi si riparte.", "Letztes Mal lag ich vorn. Heute zählt neu.", "Прошлый раз за мной. Сегодня всё заново."),
          ("You're getting closer. I noticed.", "你越来越近了，我注意到了。", "Cada vez estás más cerca. Me doy cuenta.", "Você está chegando mais perto. Eu reparei.", "Tu te rapproches. Je l'ai vu.", "Ti stai avvicinando. L'ho notato.", "Du kommst näher. Das habe ich gemerkt.", "Разрыв всё меньше. Это заметно.")],
 "loud": [("Same view as last time: my exhaust.", "和上次一样，看我的排气管吧。", "La misma vista que la última vez: mi escape.", "A mesma vista da última vez: meu escapamento.", "Même vue que la dernière fois : mon échappement.", "Stessa vista dell'ultima volta: il mio scarico.", "Gleiche Aussicht wie letztes Mal: mein Auspuff.", "Вид прежний: мой выхлоп."),
          ("Did you find the right pedal since?", "这回找到油门了吗？", "¿Ya encontraste el pedal derecho?", "Já achou o pedal da direita?", "Tu as trouvé la pédale de droite ?", "Hai trovato il pedale destro?", "Hast du das rechte Pedal gefunden?", "Нашлась правая педаль?")],
 "dry": [("At the finish I had time for a coffee.", "上次到终点后，我还喝了杯咖啡。", "En la meta me dio tiempo a un café.", "Na chegada deu tempo de tomar um café.", "À l'arrivée, j'ai eu le temps de boire un café.", "Al traguardo ho avuto tempo per un caffè.", "Im Ziel war noch Zeit für einen Kaffee.", "На финише хватило времени на кофе."),
         ("I kept your place free. Behind me.", "你的位置我留着，就在我后面。", "Te guardo el sitio. Detrás de mí.", "Guardei seu lugar. Atrás de mim.", "Je t'ai gardé ta place. Derrière moi.", "Ti tengo il posto. Dietro di me.", "Dein Platz ist frei. Hinter mir.", "Твоё место свободно. За мной.")],
 "warm": [("You drove well last time. Do it again.", "上次你开得很好，再来一次。", "La última vez corriste bien. Repítelo.", "Você correu bem da última vez. Repita.", "Belle course la dernière fois. Recommence.", "Bella gara l'ultima volta. Rifalla.", "Letztes Mal bist du gut gefahren. Noch mal so.", "В прошлый раз хорошая езда. Давай ещё."),
          ("I brought you a sandwich. No hard feelings.", "给你带了三明治，别往心里去。", "Te traje un bocadillo. Sin rencor.", "Trouxe um sanduíche para você. Sem mágoa.", "Je t'ai apporté un sandwich. Sans rancune.", "Ti ho portato un panino. Senza rancore.", "Ich habe dir ein Brot mitgebracht. Nichts für ungut.", "Вот тебе бутерброд. Без обид.")],
},
"behind": {
 "calm": [("You were quicker. I looked at where.", "上次你更快。我看过差在哪里。", "Tu ritmo fue mejor. Ya sé dónde.", "Seu ritmo foi melhor. Já sei onde.", "Tu allais plus vite. J'ai regardé où.", "Andavi più forte. Ho guardato dove.", "Du warst schneller. Ich habe nachgesehen, wo.", "Твой темп был выше. Я знаю где."),
          ("I changed two things. Let's see.", "我改了两个地方。看看效果。", "He cambiado dos cosas. A ver.", "Mudei duas coisas. Vamos ver.", "J'ai changé deux choses. On verra.", "Ho cambiato due cose. Vediamo.", "Ich habe zwei Dinge geändert. Mal sehen.", "Кое-что изменено. Посмотрим.")],
 "loud": [("Once. That happens once.", "就那一次。不会有第二次。", "Una vez. Eso pasa una vez.", "Uma vez. Isso acontece uma vez.", "Une fois. Ça n'arrive qu'une fois.", "Una volta. Succede una volta.", "Einmal. Das passiert einmal.", "Один раз. Такое бывает один раз."),
          ("Enjoy the front. In two laps it's mine.", "好好享受前面，两圈后就归我了。", "Disfruta de ir delante. En dos vueltas es mío.", "Aproveite a frente. Em duas voltas é minha.", "Profite de la tête. Dans deux tours, elle est à moi.", "Goditi il davanti. Tra due giri è mio.", "Genieß es da vorn. In zwei Runden ist es meins.", "Побудь впереди. Круга два, не больше.")],
 "dry": [("I let you past. It was your turn.", "上次是我让你的。轮到你了嘛。", "Te dejé pasar. Te tocaba.", "Eu deixei você passar. Era sua vez.", "Je t'ai laissé passer. C'était ton tour.", "Ti ho fatto passare. Toccava a te.", "Ich habe dich vorbeigelassen. Du warst dran.", "Это была вежливость. Твоя очередь."),
         ("My mechanic blames me. I blame the moon.", "机师怪我，我怪月亮。", "El mecánico me culpa a mí. Yo, a la luna.", "O mecânico culpa a mim. Eu, a lua.", "Le mécano m'accuse. Moi, j'accuse la lune.", "Il meccanico incolpa me. Io, la luna.", "Der Mechaniker gibt mir die Schuld. Ich dem Mond.", "Механик винит меня. Я виню луну.")],
 "warm": [("That was a fine race. Same again?", "上次跑得真好。再来一场？", "Fue una gran carrera. ¿Otra igual?", "Foi uma bela corrida. Outra igual?", "C'était une belle course. On remet ça ?", "È stata una bella gara. Ne facciamo un'altra?", "Das war ein schönes Rennen. Noch mal so?", "Хорошая была гонка. Повторим?"),
          ("My kids cheer for you now. Thanks for that.", "现在我的孩子都给你加油。真行。", "Ahora mis hijos te animan a ti. Gracias.", "Agora meus filhos torcem por você. Valeu.", "Mes enfants t'encouragent, maintenant. Merci bien.", "Adesso i miei figli tifano per te. Grazie tante.", "Meine Kinder jubeln jetzt für dich. Danke auch.", "Мои дети теперь болеют за тебя. Спасибо.")],
},
"streak": {
 "calm": [("You're always ahead. I keep learning.", "你总在前面。我一直在学。", "Siempre delante. Yo sigo aprendiendo.", "Você sempre na frente. Eu sigo aprendendo.", "Toujours devant. Moi, j'apprends.", "Sempre davanti. Io continuo a imparare.", "Du bist immer vorn. Ich lerne weiter.", "Ты снова впереди. Я учусь.")],
 "loud": [("I saved it all for today.", "我的实力全留到今天了。", "Me lo he guardado todo para hoy.", "Guardei tudo para hoje.", "J'ai tout gardé pour aujourd'hui.", "Ho tenuto tutto per oggi.", "Ich habe mir alles für heute aufgehoben.", "Всё припасено на сегодня.")],
 "dry": [("I know your rear lights by heart.", "你的尾灯我都背下来了。", "Me sé tus luces traseras de memoria.", "Já sei suas lanternas de cor.", "Je connais tes feux arrière par cœur.", "So a memoria le tue luci posteriori.", "Deine Rücklichter kenne ich auswendig.", "Твои задние фонари я знаю наизусть.")],
 "warm": [("One day. Then dinner is on me.", "总有一天。到时我请你吃饭。", "Algún día. Y la cena la pago yo.", "Um dia. E eu pago o jantar.", "Un jour. Et je paierai le dîner.", "Un giorno. E la cena la offro io.", "Irgendwann. Dann gebe ich ein Essen aus.", "Когда-нибудь. И ужин с меня.")],
},
"title": {
 "calm": [("The table is tight. Let's drive clean.", "积分很接近。干净地跑。", "La tabla está apretada. Corramos limpio.", "A tabela está apertada. Corrida limpa.", "C'est serré au classement. Restons propres.", "La classifica è corta. Guidiamo puliti.", "Es ist eng in der Tabelle. Fahren wir sauber.", "В таблице тесно. Едем чисто.")],
 "loud": [("That title already has my name on it.", "冠军上已经写着我的名字了。", "Ese título ya lleva mi nombre.", "Esse título já tem meu nome.", "Ce titre porte déjà mon nom.", "Quel titolo ha già il mio nome.", "Auf dem Titel steht schon mein Name.", "На этом титуле уже моё имя.")],
 "dry": [("I've cleared a shelf. Just in case.", "我腾了个架子，以防万一。", "He vaciado un estante. Por si acaso.", "Esvaziei uma prateleira. Por via das dúvidas.", "J'ai libéré une étagère. Au cas où.", "Ho svuotato una mensola. Non si sa mai.", "Ich habe ein Regal freigeräumt. Nur für den Fall.", "Полка уже свободна. На всякий случай.")],
 "warm": [("You or me, both is fine. Rather me.", "你我谁赢都好。最好是我。", "Tú o yo, da igual. Mejor yo.", "Eu ou você, tanto faz. De preferência eu.", "Toi ou moi, peu importe. Plutôt moi.", "Tu o io, va bene. Meglio io.", "Du oder ich, beides gut. Lieber ich.", "Ты или я, всё хорошо. Лучше я.")],
},
"last": {
 "calm": [("One race left. It was a good season.", "只剩一场了。这个赛季很精彩。", "Queda una carrera. Ha sido una buena temporada.", "Falta uma corrida. Foi uma boa temporada.", "Plus qu'une course. C'était une belle saison.", "Manca una gara. È stata una bella stagione.", "Noch ein Rennen. Es war eine gute Saison.", "Осталась одна гонка. Сезон удался.")],
 "loud": [("Tonight they engrave the cup. With my name.", "今晚奖杯就要刻字了。刻我的名字。", "Esta noche graban la copa. Con mi nombre.", "Hoje gravam a taça. Com meu nome.", "Ce soir, on grave la coupe. À mon nom.", "Stasera incidono la coppa. Col mio nome.", "Heute Abend wird der Pokal graviert. Mit meinem Namen.", "Вечером гравируют кубок. С моим именем.")],
 "dry": [("If I lose, I was never here.", "要是输了，就当我没来过。", "Si pierdo, nunca estuve aquí.", "Se eu perder, nunca estive aqui.", "Si je perds, je n'étais pas là.", "Se perdo, io oggi non c'ero.", "Wenn ich verliere, war ich nie hier.", "Если проиграю, меня тут не было.")],
 "warm": [("Whatever happens: thanks for this year.", "不管结果如何，谢谢你这一年。", "Pase lo que pase: gracias por este año.", "Aconteça o que acontecer: valeu por este ano.", "Quoi qu'il arrive : merci pour cette année.", "Comunque vada: grazie per quest'anno.", "Egal wie es ausgeht: danke für dieses Jahr.", "Что бы ни было: спасибо за этот год.")],
},
"hit": {
 "calm": [("We touched last time. Leave me room today.", "上次我们碰到了。今天给我留点空间。", "La última vez hubo un toque. Hoy déjame sitio.", "Da última vez houve um toque. Hoje me deixe espaço.", "Il y a eu contact. Laisse-moi de la place.", "C'è stato un contatto. Oggi lasciami spazio.", "Letztes Mal gab es Kontakt. Lass mir heute Platz.", "Был контакт. Сегодня оставь мне место.")],
 "loud": [("That dent is yours. I'm bringing it back.", "那个坑是你撞的。今天还给你。", "Esa abolladura es tuya. Te la devuelvo.", "Esse amassado é seu. Vim devolver.", "Cette bosse est à toi. Je te la rends.", "Quell'ammaccatura è tua. Te la riporto.", "Die Beule ist von dir. Ich bringe sie zurück.", "Эта вмятина твоя. Верну.")],
 "dry": [("There's still paint of yours on my door.", "你在我车门上留了点漆。", "Dejaste pintura en mi puerta.", "Você deixou tinta na minha porta.", "Tu as laissé de la peinture sur ma portière.", "Hai lasciato vernice sulla mia portiera.", "An meiner Tür ist noch Lack von dir.", "На моей двери осталась твоя краска.")],
 "warm": [("It happens. Buy me a coffee after.", "难免的。赛后请我喝杯咖啡吧。", "Son cosas que pasan. Luego me invitas a un café.", "Acontece. Depois você me paga um café.", "Ça arrive. Tu me paieras un café.", "Capita. Dopo mi offri un caffè.", "Kommt vor. Du gibst nachher einen Kaffee aus.", "Бывает. С тебя потом кофе.")],
},
"seat": {
 "calm": [("That used to be my car. Look after it.", "那曾经是我的车。好好待它。", "Ese coche era mío. Cuídalo.", "Esse carro era meu. Cuide bem dele.", "Cette voiture était la mienne. Prends-en soin.", "Quell'auto era mia. Trattala bene.", "Das war mal mein Auto. Pass gut darauf auf.", "Раньше это была моя машина. Береги её.")],
 "loud": [("You have my seat. I want it back.", "你坐的是我的位子。我要拿回来。", "Tienes mi asiento. Lo quiero de vuelta.", "Você está no meu banco. Quero de volta.", "Tu as mon baquet. Je le veux.", "Hai il mio sedile. Lo rivoglio.", "Du sitzt auf meinem Platz. Ich will ihn zurück.", "Ты на моём месте. Я его верну.")],
 "dry": [("The seat squeaks. You'll see.", "那个座椅会吱吱响。你会知道的。", "El asiento chirría. Ya lo verás.", "O banco range. Você vai ver.", "Le siège grince. Tu verras.", "Il sedile cigola. Vedrai.", "Der Sitz quietscht. Du wirst sehen.", "Сиденье скрипит. Ещё узнаешь.")],
 "warm": [("My gloves are still in there. Keep them.", "我的手套还在里面。送你了。", "Mis guantes siguen ahí. Quédatelos.", "Minhas luvas ficaram aí. São suas.", "Mes gants sont encore dedans. Garde-les.", "I miei guanti sono ancora lì. Tienili.", "Meine Handschuhe liegen noch drin. Behalte sie.", "Там мои перчатки. Оставь себе.")],
},
"oldcar": {
 "calm": [("Your old car is with me now. It runs well.", "你的旧车现在归我了。跑得不错。", "Tu viejo coche lo tengo yo. Va bien.", "Seu carro antigo está comigo. Anda bem.", "J'ai ton ancienne voiture. Elle marche bien.", "La tua vecchia auto ce l'ho io. Va bene.", "Dein altes Auto gehört jetzt mir. Es läuft gut.", "Твоя старая машина у меня. Едет хорошо.")],
 "loud": [("Your old car. Watch what it can do.", "你的旧车。看看它的真本事。", "Tu viejo coche. Mira lo que puede hacer.", "Seu carro antigo. Veja do que é capaz.", "Ton ancienne voiture. Regarde ce qu'elle sait faire.", "La tua vecchia auto. Guarda cosa sa fare.", "Dein altes Auto. Schau, was es kann.", "Твоя старая машина. Смотри, что она может.")],
 "dry": [("I have your old car. And your parking tickets.", "你的旧车在我这儿。还有你的罚单。", "Tengo tu viejo coche. Y tus multas.", "Estou com seu carro antigo. E suas multas.", "J'ai ton ancienne voiture. Et tes amendes.", "Ho la tua vecchia auto. E le tue multe.", "Ich habe dein altes Auto. Und deine Strafzettel.", "Твоя старая машина у меня. И твои штрафы.")],
 "warm": [("I'm taking good care of your old car.", "你的旧车，我好好照顾着呢。", "Cuido bien de tu viejo coche.", "Estou cuidando bem do seu carro antigo.", "Je prends soin de ton ancienne voiture.", "Tratto bene la tua vecchia auto.", "Ich passe gut auf dein altes Auto auf.", "Твоя старая машина в хороших руках.")],
},
"newteam": {
 "calm": [("New team, new colours. Same aim.", "新车队，新涂装，目标不变。", "Equipo nuevo, colores nuevos. Mismo objetivo.", "Equipe nova, cores novas. Mesmo objetivo.", "Nouvelle équipe, nouvelles couleurs. Même but.", "Squadra nuova, colori nuovi. Stesso obiettivo.", "Neues Team, neue Farben. Gleiches Ziel.", "Новая команда, новые цвета. Цель та же.")],
 "loud": [("They paid a lot for me. You'll see why.", "他们花了大价钱请我。你会明白的。", "Pagaron mucho por mí. Ya verás por qué.", "Pagaram caro por mim. Você vai ver.", "Ils ont payé cher. Tu vas voir pourquoi.", "Mi hanno pagato tanto. Vedrai perché.", "Ich war teuer. Du wirst sehen, warum.", "За меня дорого заплатили. Увидишь почему.")],
 "dry": [("New team. At least the coffee is better.", "换了车队。至少咖啡更好喝。", "Equipo nuevo. Al menos el café es mejor.", "Equipe nova. Pelo menos o café é melhor.", "Nouvelle équipe. Au moins, le café est meilleur.", "Squadra nuova. Almeno il caffè è migliore.", "Neues Team. Wenigstens besserer Kaffee.", "Новая команда. Хоть кофе лучше.")],
 "warm": [("First day with the new team. Wish me luck.", "在新车队的第一天。祝我好运吧。", "Primer día con el equipo nuevo. Deséame suerte.", "Primeiro dia na equipe nova. Me deseje sorte.", "Premier jour dans l'équipe. Souhaite-moi bonne chance.", "Primo giorno con la squadra nuova. Augurami fortuna.", "Erster Tag im neuen Team. Wünsch mir Glück.", "Первый день в новой команде. Пожелай удачи.")],
},
"rain": {
 "calm": [("First the water. Then the race.", "先对付雨水，再比赛。", "Primero, el agua. Luego, la carrera.", "Primeiro a água. Depois a corrida.", "D'abord la pluie. Ensuite la course.", "Prima l'acqua. Poi la gara.", "Erst das Wasser. Dann das Rennen.", "Сначала вода. Потом гонка.")],
 "loud": [("Rain? I ordered it.", "下雨？是我点的。", "¿Lluvia? La pedí yo.", "Chuva? Eu que pedi.", "La pluie ? C'est moi qui l'ai commandée.", "Pioggia? L'ho ordinata io.", "Regen? Den habe ich bestellt.", "Дождь? По моему заказу.")],
 "dry": [("I washed the car yesterday. Of course.", "我昨天刚洗了车。果然下雨。", "Ayer lavé el coche. Cómo no.", "Lavei o carro ontem. Claro.", "J'ai lavé la voiture hier. Évidemment.", "Ieri ho lavato l'auto. Ovviamente.", "Gestern habe ich das Auto gewaschen. Natürlich.", "Вчера машина была помыта. Конечно.")],
 "warm": [("Careful out there. It's slippery.", "路上小心，很滑。", "Cuidado ahí fuera. Resbala.", "Cuidado aí fora. Está liso.", "Fais attention. Ça glisse.", "Attenzione là fuori. Si scivola.", "Pass auf dich auf. Es ist rutschig.", "Осторожнее там. Скользко.")],
},
"guest": {
 "calm": [("First time in one of these. Take your time.", "第一次开这种车吧。慢慢来。", "Primera vez en este coche. Con calma.", "Primeira vez neste carro. Com calma.", "Première fois dans cette voiture. Vas-y doucement.", "Prima volta su quest'auto. Con calma.", "Das erste Mal in so einem Auto. Lass dir Zeit.", "Первый раз в такой машине. Не спеши.")],
 "loud": [("Guests drive behind me.", "客人排在我后面。", "Las visitas van detrás de mí.", "Visita fica atrás de mim.", "Les invités roulent derrière moi.", "Gli ospiti stanno dietro di me.", "Gäste fahren hinter mir.", "Гости едут за мной.")],
 "dry": [("Not your usual car. Don't sneeze.", "这不是你平时的车。别打喷嚏。", "No es tu coche de siempre. No estornudes.", "Não é seu carro de sempre. Não espirre.", "Ce n'est pas ta voiture habituelle. N'éternue pas.", "Non è la tua solita auto. Non starnutire.", "Nicht dein übliches Auto. Nicht niesen.", "Это не твоя обычная машина. Не чихай.")],
 "warm": [("Good to have you here. Enjoy the car.", "欢迎你来。好好享受这辆车。", "Qué bien tenerte aquí. Disfruta del coche.", "Bom ter você aqui. Aproveite o carro.", "Ça fait plaisir de te voir ici. Profite bien.", "Che bello averti qui. Goditi l'auto.", "Schön, dass du da bist. Genieß das Auto.", "Хорошо, что ты здесь. Наслаждайся машиной.")],
},
"cold": {
 "calm": [("Good surface today. See you after.", "今天路面不错。赛后见。", "Buen asfalto hoy. Nos vemos luego.", "Pista boa hoje. Até depois.", "Bonne piste aujourd'hui. À tout à l'heure.", "Bella pista oggi. A dopo.", "Die Strecke ist gut heute. Bis nachher.", "Трасса сегодня хороша. Увидимся после."),
          ("Breathe out at the first corner.", "第一个弯，先呼一口气。", "Suelta el aire en la primera curva.", "Solte o ar na primeira curva.", "Respire au premier virage.", "Respira alla prima curva.", "In der ersten Kurve ausatmen.", "На первом повороте выдохни.")],
 "loud": [("I know where I'll park: in first place.", "我知道我该停哪儿：第一名。", "Ya sé dónde aparco: en el primer puesto.", "Já sei onde vou parar: em primeiro.", "Je sais où je vais me garer : à la première place.", "So già dove parcheggio: al primo posto.", "Ich weiß schon, wo ich parke: auf Platz eins.", "Я знаю, где припаркуюсь: на первом месте."),
          ("They can start the music now.", "可以放音乐了。", "Ya pueden poner la música.", "Já podem soltar a música.", "Ils peuvent lancer la musique.", "Possono far partire la musica.", "Sie können schon mal die Musik anmachen.", "Можно включать музыку.")],
 "dry": [("Same corners as last year. I checked.", "弯道和去年一样。我查过了。", "Las mismas curvas que el año pasado. Lo he mirado.", "As mesmas curvas do ano passado. Eu conferi.", "Les mêmes virages que l'an dernier. J'ai vérifié.", "Le stesse curve dell'anno scorso. Ho controllato.", "Dieselben Kurven wie letztes Jahr. Ich habe nachgesehen.", "Повороты те же, что в прошлом году. Проверено."),
         ("The car is fine. I'm told I am too.", "车没问题。据说我也没问题。", "El coche está bien. Dicen que yo también.", "O carro está bem. Dizem que eu também.", "La voiture va bien. Moi aussi, paraît-il.", "L'auto sta bene. Anch'io, dicono.", "Dem Auto geht es gut. Mir angeblich auch.", "Машина в порядке. Я, говорят, тоже.")],
 "warm": [("Lovely day for it. Good luck.", "天气真好，祝好运。", "Bonito día para correr. Suerte.", "Dia lindo para correr. Boa sorte.", "Belle journée pour ça. Bonne chance.", "Bella giornata per correre. Buona fortuna.", "Schöner Tag dafür. Viel Glück.", "Отличный день для гонки. Удачи."),
          ("There's soup at our tent afterwards.", "赛后来我们帐篷喝汤。", "Luego hay sopa en nuestra carpa.", "Depois tem sopa na nossa tenda.", "Il y a de la soupe chez nous après.", "Dopo c'è la zuppa da noi.", "Nachher gibt es Suppe bei uns im Zelt.", "После гонки у нас в палатке суп.")],
},
"beat": {
 "calm": [("Well driven. I had a good view.", "开得好。我看得很清楚。", "Bien conducido. Lo vi de cerca.", "Boa corrida. Vi de perto.", "Bien joué. J'ai tout vu.", "Bella guida. Ho visto tutto.", "Gut gefahren. Ich habe es gesehen.", "Хорошая езда. Мне было видно."),
          ("Today it was you. Noted.", "今天你更强。我记下了。", "Hoy te tocó a ti. Anotado.", "Hoje foi você. Anotado.", "Aujourd'hui, c'était toi. C'est noté.", "Oggi è toccata a te. Me lo segno.", "Heute warst du besser. Notiert.", "Сегодня лучше ты. Запишу.")],
 "loud": [("Luck. Nothing but luck.", "运气。纯粹是运气。", "Suerte. Nada más que suerte.", "Sorte. Só sorte.", "De la chance. Rien d'autre.", "Fortuna. Solo fortuna.", "Glück. Nichts als Glück.", "Везение. Просто везение."),
          ("My tyres were cold. All race.", "我的轮胎是冷的。整场都是。", "Mis neumáticos estaban fríos. Toda la carrera.", "Meus pneus estavam frios. A corrida toda.", "Mes pneus étaient froids. Toute la course.", "Le mie gomme erano fredde. Tutta la gara.", "Meine Reifen waren kalt. Das ganze Rennen.", "Шины были холодные. Всю гонку.")],
 "dry": [("I was admiring the landscape.", "我在欣赏风景。", "Estaba admirando el paisaje.", "Eu estava admirando a paisagem.", "J'admirais le paysage.", "Ammiravo il paesaggio.", "Ich habe die Landschaft bewundert.", "Красивые тут виды. Отвлекают."),
         ("Fine. The trophy is ugly anyway.", "算了。反正奖杯也不好看。", "Vale. El trofeo es feo igualmente.", "Tudo bem. O troféu é feio mesmo.", "Bon. Le trophée est moche, de toute façon.", "Va bene. Tanto il trofeo è brutto.", "Na gut. Der Pokal ist sowieso hässlich.", "Ладно. Кубок всё равно некрасивый.")],
 "warm": [("That was fun. Come by for soup.", "真有意思。来喝碗汤吧。", "Qué divertido. Pásate por la sopa.", "Foi divertido. Passe lá para a sopa.", "C'était bien. Viens prendre la soupe.", "Divertente. Passa per la zuppa.", "Das hat Spaß gemacht. Komm auf eine Suppe vorbei.", "Было здорово. Заходи на суп."),
          ("Good race. Really.", "跑得好，真的。", "Buena carrera. De verdad.", "Boa corrida. De verdade.", "Belle course. Vraiment.", "Bella gara. Davvero.", "Gutes Rennen. Ehrlich.", "Хорошая гонка. Правда.")],
},
"lost": {
 "calm": [("The next one may be yours.", "下次也许就是你。", "La próxima puede ser tuya.", "A próxima pode ser sua.", "La prochaine sera peut-être la tienne.", "La prossima può essere tua.", "Nächstes Mal vielleicht du.", "Следующая может быть твоей."),
          ("You lose time on the way out of corners.", "你出弯时丢时间了。", "Pierdes tiempo al salir de las curvas.", "Você perde tempo na saída das curvas.", "Tu perds du temps en sortie de virage.", "Perdi tempo in uscita di curva.", "Du verlierst Zeit am Kurvenausgang.", "Ты теряешь время на выходе из поворотов.")],
 "loud": [("Did you enjoy the show?", "表演好看吗？", "¿Te gustó el espectáculo?", "Gostou do show?", "Le spectacle t'a plu ?", "Ti è piaciuto lo spettacolo?", "Hat dir die Vorstellung gefallen?", "Понравилось представление?"),
          ("As I said. Ahead of you.", "我说过，在你前面。", "Lo dije. Delante de ti.", "Eu disse. Na sua frente.", "Je l'avais dit. Devant toi.", "L'avevo detto. Davanti a te.", "Sag ich doch. Vor dir.", "Как и было сказано. Впереди тебя.")],
 "dry": [("You drive very politely.", "你开车真有礼貌。", "Conduces con mucha educación.", "Você dirige com muita educação.", "Tu conduis très poliment.", "Guidi con molta educazione.", "Du fährst sehr höflich.", "Ты очень вежливо ездишь."),
         ("I'd go slower, but then it gets late.", "我想慢点，可那就太晚了。", "Iría más lento, pero se hace tarde.", "Eu iria mais devagar, mas fica tarde.", "Je ralentirais bien, mais il se fait tard.", "Rallenterei, ma si fa tardi.", "Ich würde langsamer fahren, aber dann wird es spät.", "Можно и медленнее, но уже поздно.")],
 "warm": [("Don't be hard on yourself.", "别太为难自己。", "No te castigues.", "Não se cobre tanto.", "Ne t'en veux pas.", "Non prendertela.", "Sei nicht so streng mit dir.", "Не ругай себя."),
          ("You'll get me next time. I can feel it.", "下次你会赢我。我有预感。", "La próxima me ganas. Lo presiento.", "Na próxima você me vence. Eu sinto.", "La prochaine fois, tu m'auras. Je le sens.", "La prossima mi batti. Me lo sento.", "Nächstes Mal kriegst du mich. Ich spüre es.", "В следующий раз обгонишь. Чувствую.")],
},
"won": {
 "calm": [("The win is yours. Deserved.", "胜利是你的，应得的。", "La victoria es tuya. Merecida.", "A vitória é sua. Merecida.", "La victoire est à toi. Méritée.", "La vittoria è tua. Meritata.", "Der Sieg gehört dir. Verdient.", "Победа твоя. Заслуженно.")],
 "loud": [("Enjoy it. I'm back next week.", "好好享受。下周我就回来。", "Disfrútalo. Vuelvo la semana que viene.", "Aproveite. Semana que vem eu volto.", "Profite. Je reviens la semaine prochaine.", "Goditela. La prossima settimana torno.", "Genieß es. Nächste Woche bin ich wieder da.", "Радуйся. На той неделе я вернусь.")],
 "dry": [("First place. So that's where it is.", "第一名。原来在那儿。", "El primer puesto. Así que estaba ahí.", "Primeiro lugar. Então era ali.", "La première place. C'était donc là.", "Il primo posto. Ecco dov'era.", "Platz eins. Da ist er also.", "Первое место. Вот оно где.")],
 "warm": [("You should have seen your crew jump.", "你真该看看你的车队跳起来的样子。", "Tenías que ver saltar a tu equipo.", "Você tinha que ver sua equipe pulando.", "Tu aurais dû voir ton équipe sauter.", "Dovevi vedere i tuoi saltare.", "Du hättest dein Team springen sehen sollen.", "Твоя команда прыгала от радости.")],
},
"champ": {
 "calm": [("The title suits you.", "冠军很适合你。", "El título te sienta bien.", "O título combina com você.", "Le titre te va bien.", "Il titolo ti sta bene.", "Der Titel steht dir gut.", "Титул тебе идёт.")],
 "loud": [("Keep the cup clean. Next year it's mine.", "把奖杯擦干净。明年归我。", "Limpia la copa. El año que viene es mía.", "Cuide da taça. Ano que vem é minha.", "Garde la coupe propre. L'an prochain, elle est à moi.", "Tieni lucida la coppa. L'anno prossimo è mia.", "Halt den Pokal sauber. Nächstes Jahr hole ich ihn.", "Береги кубок. Через год он мой.")],
 "dry": [("Then my shelf stays empty.", "看来我的架子还得空着。", "Pues mi estante se queda vacío.", "Então minha prateleira fica vazia.", "Mon étagère restera vide, alors.", "Allora la mia mensola resta vuota.", "Dann bleibt mein Regal eben leer.", "Значит, моя полка останется пустой.")],
 "warm": [("I'm telling everyone I know you.", "我要告诉所有人我认识你。", "Voy a decir a todos que te conozco.", "Vou contar a todo mundo que conheço você.", "Je vais dire à tout le monde que je te connais.", "Dirò a tutti che ti conosco.", "Ich erzähle allen, dass ich dich kenne.", "Всем расскажу, что знаю тебя.")],
},
"theirs": {
 "calm": [("It was close all year. Thank you.", "整年都很接近。谢谢你。", "Fue reñido todo el año. Gracias.", "Foi disputado o ano todo. Valeu.", "C'était serré toute l'année. Merci.", "Combattuto tutto l'anno. Grazie.", "Es war das ganze Jahr eng. Danke.", "Весь год было близко. Спасибо.")],
 "loud": [("The title is mine. Say it slowly.", "冠军是我的。慢慢念一遍。", "El título es mío. Dilo despacio.", "O título é meu. Repita devagar.", "Le titre est à moi. Répète lentement.", "Il titolo è mio. Dillo piano.", "Der Titel ist meiner. Sag es langsam.", "Титул мой. Повтори медленно.")],
 "dry": [("The shelf is taken now.", "架子现在摆上了。", "El estante ya está ocupado.", "A prateleira já tem dono.", "L'étagère est prise, maintenant.", "La mensola adesso è occupata.", "Das Regal ist jetzt belegt.", "Полка теперь занята.")],
 "warm": [("Half of it is yours. I mean it.", "有一半是你的。真心的。", "La mitad es tuya. En serio.", "Metade é sua. É sério.", "La moitié est à toi. Vraiment.", "Metà è tua. Dico sul serio.", "Die Hälfte davon gehört dir. Im Ernst.", "Половина твоя. Серьёзно.")],
},
}

# ---- what a sponsor wishes: {0} a name, a track or a number
WISHES = {
    "podium": ("In the top three", "进入前三", "Entre los tres primeros", "Entre os três primeiros", "Dans les trois premiers", "Tra i primi tre", "Unter den ersten drei", "В первой тройке"),
    "win": ("Win a race", "赢一场比赛", "Gana una carrera", "Vença uma corrida", "Gagne une course", "Vinci una gara", "Gewinne ein Rennen", "Выиграй гонку"),
    "six": ("In the top six", "进入前六", "Entre los seis primeros", "Entre os seis primeiros", "Dans les six premiers", "Tra i primi sei", "Unter den ersten sechs", "В первой шестёрке"),
    "row": ("Top six in a row", "连续进入前六", "Seis primeros, seguidas", "Seis primeiros, seguidas", "Six premiers, d'affilée", "Primi sei, di fila", "Erste sechs, am Stück", "Шестёрка подряд"),
    "beat": ("Ahead of {0}", "领先 {0}", "Por delante de {0}", "À frente de {0}", "Devant {0}", "Davanti a {0}", "Vor {0}", "Впереди: {0}"),
    "track": ("Top three: {0}", "前三：{0}", "Tres primeros: {0}", "Três primeiros: {0}", "Trois premiers : {0}", "Primi tre: {0}", "Erste drei: {0}", "Тройка: {0}"),
    "gain": ("Places won in one race: {0}", "一场比赛超越名次：{0}", "Puestos ganados en una carrera: {0}", "Posições ganhas em uma corrida: {0}", "Places gagnées en une course : {0}", "Posizioni guadagnate in una gara: {0}", "Plätze gutgemacht in einem Rennen: {0}", "Отыграть мест за гонку: {0}"),
    "old": ("In a car from before {0}", "驾驶 {0} 年以前的车", "Con un coche anterior a {0}", "Com um carro anterior a {0}", "Avec une voiture d'avant {0}", "Con un'auto prima del {0}", "Mit einem Auto von vor {0}", "На машине до {0} года"),
    "rain": ("Top six in the rain", "雨中进入前六", "Seis primeros con lluvia", "Seis primeiros na chuva", "Six premiers sous la pluie", "Primi sei sotto la pioggia", "Erste sechs bei Regen", "Шестёрка в дождь"),
    "table": ("Final table: {0} or better", "最终排名：第 {0} 或更高", "Tabla final: {0} o mejor", "Tabela final: {0} ou melhor", "Classement final : {0} ou mieux", "Classifica finale: {0} o meglio", "Endtabelle: {0} oder besser", "Итог сезона: {0} или выше"),
}

# ---- what happened: {0}, {1}: a driver, a team, a car, an amount
NEWS = {
    "move": ("{0} drives for {1} now", "{0} 转会到 {1}", "{0} corre ahora con {1}", "{0} agora corre pela {1}", "{0} roule maintenant pour {1}", "{0} ora corre per {1}", "{0} fährt jetzt für {1}", "{0} теперь в {1}"),
    "title": ("{0} wins the title", "{0} 夺得总冠军", "{0} gana el título", "{0} conquista o título", "{0} remporte le titre", "{0} vince il titolo", "{0} holt den Titel", "Титул: {0}"),
    "bought": ("{0} bought your old {1}", "{0} 买了你的旧 {1}", "{0} compró tu viejo {1}", "{0} comprou seu antigo {1}", "{0} a racheté ton ancienne {1}", "{0} ha comprato la tua vecchia {1}", "{0} hat dein altes Auto gekauft: {1}", "{0}: куплена твоя старая {1}"),
    "back": ("For sale again: your old {0}", "你的旧 {0} 又在出售", "A la venta otra vez: tu viejo {0}", "À venda de novo: seu antigo {0}", "De nouveau en vente : ton ancienne {0}", "Di nuovo in vendita: la tua vecchia {0}", "Wieder zu haben: dein altes Auto, {0}", "Снова в продаже: твоя старая {0}"),
    "newcar": ("{0} has a new car: {1}", "{0} 换了新车：{1}", "{0} estrena coche: {1}", "{0} está de carro novo: {1}", "{0} a une nouvelle voiture : {1}", "{0} ha un'auto nuova: {1}", "{0} hat ein neues Auto: {1}", "{0}: новая машина, {1}"),
    "paid": ("{0} pays {1}", "{0} 支付 {1}", "{0} paga {1}", "{0} paga {1}", "{0} verse {1}", "{0} paga {1}", "{0} zahlt {1}", "{0} платит {1}"),
    "gone": ("{0} has left", "{0} 不再赞助", "{0} se retira", "{0} saiu", "{0} s'en va", "{0} se ne va", "{0} ist ausgestiegen", "{0} уходит"),
    "loan": ("The club lends you {0}", "俱乐部借给你 {0}", "El club te presta {0}", "O clube empresta {0}", "Le club te prête {0}", "Il club ti presta {0}", "Der Club leiht dir {0}", "Клуб одолжил {0}"),
    "tax": ("Tax: {0}", "缴税：{0}", "Impuestos: {0}", "Impostos: {0}", "Impôts : {0}", "Tasse: {0}", "Steuern: {0}", "Налоги: {0}"),
    "patch": ("The club patched up your car", "俱乐部帮你修了修车", "El club arregló tu coche", "O clube deu um jeito no seu carro", "Le club a rafistolé ta voiture", "Il club ti ha sistemato l'auto", "Der Club hat dein Auto geflickt", "Клуб подлатал твою машину"),
    "taken": ("You take the seat of {0}", "你接替了 {0} 的席位", "Ocupas el asiento de {0}", "Você assume o lugar de {0}", "Tu prends la place de {0}", "Prendi il posto di {0}", "Du übernimmst den Platz von {0}", "Ты занимаешь место: {0}"),
    "met": ("{0}: goal reached, {1}", "{0}：目标达成，{1}", "{0}: objetivo cumplido, {1}", "{0}: meta cumprida, {1}", "{0} : objectif atteint, {1}", "{0}: obiettivo raggiunto, {1}", "{0}: Ziel erreicht, {1}", "{0}: цель достигнута, {1}"),
    "missed": ("{0}: goal missed", "{0}：未达目标", "{0}: objetivo no cumplido", "{0}: meta não cumprida", "{0} : objectif manqué", "{0}: obiettivo mancato", "{0}: Ziel verfehlt", "{0}: цель не достигнута"),
    "up": ("{0} moves up with you", "{0} 和你一起升级", "{0} asciende contigo", "{0} sobe com você", "{0} monte avec toi", "{0} sale con te", "{0} steigt mit dir auf", "{0}: тоже классом выше"),
}

CHAMPION = ("You win the title", "你夺得总冠军", "Ganas el título", "Você conquista o título", "Tu remportes le titre", "Vinci il titolo", "Du holst den Titel", "Титул твой")

# ---- in the game, after a race: the points so far and the place in the table
TABLE = ("Points: {0}   Table: {1}", "积分：{0}   排名：{1}", "Puntos: {0}   Tabla: {1}", "Pontos: {0}   Tabela: {1}", "Points : {0}   Classement : {1}", "Punti: {0}   Classifica: {1}", "Punkte: {0}   Tabelle: {1}", "Очки: {0}   Место: {1}")
PRACTICE = ("Practice", "练习", "Entrenamiento", "Treino", "Essais", "Prove", "Training", "Тренировка")
SPACE = {"en": ",", "zh": ",", "es": ".", "pt-br": ".", "fr": "\u202f", "it": ".", "de": ".", "ru": "\u00a0"}


def col(lang):
    return LANGS.index(lang) if lang in LANGS else 0


def of(row, lang, *args):
    t = row[col(lang)]
    for i, a in enumerate(args):
        t = t.replace("{%d}" % i, str(a))
    return t


def money(n, lang):
    return format(int(n), ",").replace(",", SPACE.get(lang, ",")) + " Cr."


def says(when, voice, pick, lang):
    """One line of a driver; pick: any number, the same one gives the same line."""
    lines = SAYS[when][voice]
    return lines[pick % len(lines)][col(lang)]
