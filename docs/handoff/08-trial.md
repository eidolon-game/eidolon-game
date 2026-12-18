# Trial08 · Primo percorso tecnico di Kael

18 dicembre 2026 · 08 → Integrazione, revisione visiva e 19

**Stato.** Primo incremento in C++ e Python. Due incontri e tre punti di ripartenza in una scena tecnica separata. Il test standalone raggiunge la vittoria dopo due morti e due ripartenze. La scena non è stata generata o giocata in Unreal. Restano aperti sia i primi **15 secondi** con Kael riggato, sia la sequenza di **circa 15 minuti** con un giocatore. Questo primo percorso è breve. Non contiene ritardi per raggiungere la durata desiderata.

## Responsabilità e basi

| Ambito | Riferimenti e decisioni |
| --- | --- |
| 08 | Ramo locale Game `feature/08-trial`, base `f8cee0995e6b4fecc70d8d8a8e1d4fdfe7d06f03`, codice e test `b722cecec7155a4514834155bec28dcd5ac6e10a`. Nove file nuovi. Docs sul ramo omonimo da `5e20ec3`, prenotazione `5d4ad9e` |
| 00 | Confermare la base effettiva, la firma di `Configure`, il pawn e la compatibilità UE. Punti d'ingresso, schema, HUD, manifest e livelli della campagna invariati |
| Revisione, 10 e 14 | Kael, rig, animazioni, camera e primo controllo di locomozione. Nessun rig integrato o nuovo asset definitivo |
| 11 e 19 | Confrontare dimensioni del mostro e del drago con i modelli disponibili. A 19 restano ambienti, build e prove Windows. Nessun intervento sulle sue scene |

Il primo incarico nel canone di Eidolon prevede mostri. La Zecca d'ossario è presente in `abyss_002_authored.json` e ha una classe dedicata. Nessun via libera narrativo rilevato per introdurre qui un drago o la corsa sul muro. Entrambi sono confinati a `/Game/Eidolon/QA/Trial08`. Nessuna assegnazione a boss, città o piano canonico.

## Cosa provare in gioco

| Azione | Ingresso e criterio | Evidenza attuale |
| --- | --- | --- |
| Cammino e corsa | WASD o stick. Camminare 2 m, poi correre per 3 m con Maiusc o L3 | Callback avanti e sprint eseguiti. Distanze e velocità osservate in fixture |
| Salto | Spazio o A. Stacco, salita di almeno 65 cm e atterraggio | Osservazioni simulate. Un volo interrotto non basta |
| Schivata | Q o B da terra. Richiesti spostamento e finestra attiva | Callback reale, stamina e invulnerabilità. Rotolamento da animare |
| Checkpoint 1 e muro | E o X al punto 1. Costeggiare a sinistra il muro, correre verso il varco e saltare fra le strisce. Tenere avanti | Traccia, normale e fisica sostituite. Provata perdita di contatto, ripristino gravità e atterraggio oltre 14 m. Verificare camera e collisione reale |
| Mostro | E o X al punto 2. Schivare il balzo. Attacchi sinistro o RB, destro o RT. Parata F o LB | Zecca esistente, balzo e applicazione dei colpi eseguiti. Il contatto fisico del balzo e la parata restano da collaudare |
| Drago tecnico | E o X al punto 3. Affondo, onda frontale, contrattacco sul fianco | Salute e danni Arena, regole Rootclaw e Riftroot. Combo letale, schivata e vittoria provate su fixture. Geometria provvisoria |
| Morte e ripresa | Cadere dopo il punto 1 oppure farsi sconfiggere al 3. Premere R o Y e confermare pawn vivo, checkpoint giusto e nessun nemico residuo | Fallimento dello spawn o del possesso conserva il vecchio pawn. Un riavvio da vivo non certifica la morte |
| Chiusura | Sconfiggere il drago dopo una ripresa da morte. Se manca la prova, R o Y ripropone il drago | `trial_complete` solo dopo vittoria e ripresa da morte. Durata sconosciuta |

I checkpoint durano per la sessione della mappa. Il GameMode conserva la fase, poi usa il percorso di spawn del pawn del progetto e il controller esistente. Chiudendo il livello si torna all'inizio. Nessun secondo formato di salvataggio. Il sottosistema comune può leggere lo slot all'avvio come di consueto. Trial08 evita scritture, accrediti, ricompense e cambi di capitolo. L'HUD ereditato può ancora mostrare l'obiettivo della campagna attiva. Usare una copia QA con profilo di prova. 00 e 05 valutino l'esclusione della riga in quella mappa.

## File e attacchi per gli asset

- `Source/Eidolon/Quest/Trial/EidolonTrialRules.h` verifica il movimento e conserva le fasi. `EidolonTrialGameMode.h/.cpp` collega interazioni, checkpoint, log e sconfitta. `EidolonTrialDragon.h/.cpp` aggiunge l'avversario di prova. Nessun file comune modificato. Tre WAV segnalati da LFS sono esclusi.
- `scripts/create_trial_08.py` riusa il generatore graybox e rifiuta una mappa già presente. Conservare tag univoci, classi e punti di appoggio. Il muro fisico `trial_wall` deve essere un StaticMeshActor con collisione Visibility, faccia verso +Y a y = −650 cm. Il tratto corre lungo +X. I TargetPoint sono `trial_motion`, `trial_monster`, `trial_monster_spawn`, `trial_dragon`, `trial_dragon_spawn`. Un solo PlayerStart `trial_start`.
- Nella copia QA assegnare alle impostazioni del mondo una sottoclasse di `AEidolonTrialGameMode`. Usare un DefaultPawnClass derivato da `AEidolonCharacter`. Agganciare il rig al componente Mesh, conservare capsula 42 × 96 cm di raggio e semialtezza e disattivare la sola resa di PrototypeBody quando il rig è pronto. Per l'animazione leggere velocità, IsFalling, lo stato C++ IsDodging e `IsOnTrialWall()` sul GameMode. Evitare doppio spostamento da root motion.
- `MonsterClass` e `DragonClass` accettano sottoclassi di Zecca e drago. Mantenere il ricevitore Arena e la sua collisione. Sostituire la sfera e i componenti visivi `trial_proxy` senza aggiungere hitbox concorrenti. Correggere la scala locale per il profilo boss ×2,5. `IsStriking()` e `IsWaving()` segnalano i cicli. La logica di danno appartiene al codice.

## Riproduzione e integrazione

Su Game `f8cee09` basta `Eidolon-08-Trial.patch`. SHA-256 `c99034caaa7505018f43f349a047f84b6d555268209f9cf6f4ffd79b34f7f786`. Riapplicazione su indice temporaneo verificata contro il tree `3fa014dc4178fae0c730d8bea7d2cdccd63149d3`.

Su Game cloud `863c0e14770bf5b4361c750bc9a2bda28c209f97` servono prima due estratti del lavoro precedente. `Eidolon-08-Trial-prerequisiti.patch` contiene gli header Route, il generatore riusato e la fixture transport. `Eidolon-08-Trial-00.patch` contiene solo la proposta esistente per `EidolonArenaEnemy.h/.cpp` da `8eb466a`. **Solo 00** può integrare questa dipendenza condivisa. La firma `Configure(Type, Difficulty, false)` impedisce il credito di campagna. Escludere le patch già presenti. Sulle due copie temporanee il test dà lo stesso risultato. Nessuna verifica sul checkout unificato di 19.

Dalla radice di una copia Game con i prerequisiti presenti, indicando come PATCH il percorso della patch nuova, omettere le prime due righe se il codice è già applicato.

```bash
git apply --check "$PATCH"
git apply "$PATCH"
python3 -B scripts/validate_source.py
python3 -B scripts/create_trial_08.py --validate
python3 -B tests/trial/verify.py
python3 -B tests/trial/verify.py --sanitize
python3 -B tests/route_packages.py -v
python3 -B scripts/create_authored_campaign_maps.py --validate
out=$(mktemp -d)
for name in ossuary_tick rootclaw_attack riftroot_attack first_descent_interaction_range route_input
do
  c++ -std=c++17 -Wall -Wextra -Werror -pedantic "tests/$name.cpp" -o "$out/$name" && "$out/$name" || exit 1
done
```

Eseguiti con GCC 14.2 e Python 3.12.14. Passano il controllo sorgente e layout, sei controlli di regressione, cinque suite C++ e Trial08 anche con ASan e UBSan. `tests/trial/verify.py` acquisisce le chiamate del generatore in memoria, controlla le assegnazioni di input e compila i metodi del checkout. `host.h` sostituisce servizi del motore, collisioni, controller, clock ed editor. `probe.h` fornisce osservazioni anche a 30, 60 e 120 Hz, verifica errori e rientri. Queste frequenze non sono misure di prestazione. Nessuna esecuzione di UHT, costruttori grafici, animazioni, input fisico, file SaveGame o partita UE.

## Prossimo collaudo con 00 e 19

Su una copia di prova con modulo editor già compilato. Da radice Game, esempio Bash con EDITOR_CMD ed EDITOR impostati ai rispettivi eseguibili Unreal.

```bash
"$EDITOR_CMD" "$PWD/Eidolon.uproject" -run=pythonscript -script="$PWD/scripts/create_trial_08.py" -unattended -nullrhi -log
"$EDITOR" "$PWD/Eidolon.uproject" /Game/Eidolon/QA/Trial08 -game -log
```

Qui mancano UnrealEditor, UnrealEditor-Cmd, il modulo Python unreal e le mappe. Comandi UE non eseguiti. In gioco prima verificare 15 secondi dalla camera di Kael con rig, transizioni e schivata. Poi provare l'intera sequenza con tastiera e pad e annotare i tempi dei log `TRIAL08` dal primo movimento a `trial_complete`, i ritentativi e i blocchi. Cronometrare anche il tempo reale della persona. Confermare che gli slot di campagna siano invariati. Usare le misure per decidere quali sfide approfondire verso i 15 minuti. Nessun tempo simulato conta come partita.
