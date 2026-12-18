# Trial08 · Stato di Kael per l’animazione

**Consegna 08 a Integrazione e revisione visiva, 18 dicembre 2026.** Ramo locale `feature/08-trial`. Game da `e471e00250a7474dec9385904f583f7bfadf7cee` a `02992671e512a063c72b2d5f78ff49653dab6b71`. Docs da `f6dfd5c`, prenotazione `d475596`. Riletti 23 PR Game, 19 Docs, 15 Tools. Nessun intervento su personaggio comune, input, HUD, campagna, dati di salvataggio, asset o candidato Windows.

## Innesto per 00, 10 e 14

Nella sola mappa tecnica `/Game/Eidolon/QA/Trial08`, usare una sottoclasse di `AEidolonTrialGameMode` e un pawn derivato da `AEidolonCharacter`. Applicare il rig a Mesh, mantenere la capsula di raggio 42 e semialtezza 96 cm e nascondere la sola resa di PrototypeBody quando il rig è pronto. La telecamera e CharacterMovement restano quelli del progetto. 19 conserva ambienti, build e prova Windows.

In Event Blueprint Update Animation, sul thread di gioco, usare Try Get Pawn Owner come Subject. Da Get Game Mode ottenere EidolonTrialGameMode e chiamare la funzione pura `ReadTrialPawnState`. Copiare i risultati in variabili locali all’istanza per il grafo. Azzerarle anche se manca il GameMode di prova. Il GameMode è disponibile nell’istanza standalone con autorità. Il metodo non è pensato per un client remoto o per il thread di valutazione dell’animazione.

| Campo | Significato verificato in C++ |
| --- | --- |
| Valore di ritorno | Vero solo per il pawn attuale del giocatore 0 nella prova inizializzata. Falso azzera tutte le uscite. Dopo R / Y riprendere il nuovo owner |
| bDodgeInvulnerable | Finestra di immunità accettata da Dodge. La pressione di Q / B durante la parata non basta. La durata del rotolamento resta alla revisione |
| bDefeated | Salute esaurita anche se la ripresa fallisce. Ha priorità sulle altre due uscite |
| bWallRunning | Corsa attiva sul muro per quel pawn. La sola caduta e il contatto con una normale errata non bastano |

## Cosa serve alla prima prova di 15 secondi

- Cammino, corsa e salto usano velocità orizzontale, IsFalling e atterraggio. A pieno passo il limite è 400 cm/s e in sprint 650. La soglia proposta di 220 cm/s di Game #17 `e008eea` classificherebbe il cammino pieno come corsa. Verificare anche la velocità impostata dal movimento. Qui non è stato adottato il selettore della PR.
- Schivata e sconfitta in `EidolonCharacter.h` erano accessibili solo da C++. La prova ora espone entrambe al Blueprint. In `EidolonCharacter.cpp` la finestra è 0,30 s. La proposta Docs #11 `2ab9a19` indica 0,22 s su 0,55 s totali. Conservare il movimento di LaunchCharacter evitando uno spostamento doppio dal montage.
- Il catalogo Game #17 ha 22 riferimenti ad asset nulli. Il glTF di Tools #8 `a5dd119` contiene nove nodi e sette clip per attesa, passo, corsa, sprint, due attacchi e schivata. Mancano mesh, skin e clip per salto, muro e morte in quel prototipo. Attacchi e parata rimangono a 00, 01, 02 e 14 per i segnali autorevoli. I colpi del pawn applicano subito il danno e hanno recupero di 0,45 e 0,95 s. Nessun danno da notify.
- Dopo il primo controllo con rig, provare muro e atterraggio, Zecca, drago tecnico, morte e ripartenza da checkpoint di sessione. Per gli asset di 11 usare MonsterClass e DragonClass mantenendo collisione e ricevitore Arena. Per il drago usare IsStriking e IsWaving. Conservare la scena separata dal canone. Cronometrare con una persona dal primo movimento a `trial_complete`. Il percorso è ancora breve e la durata obiettivo di circa 15 minuti non è stata misurata.

## File, applicazione e test

Solo quattro file nell’incremento. `Source/Eidolon/Quest/Trial/EidolonTrialGameMode.h` e `.cpp` per la lettura, `tests/trial/probe.h` e `tests/trial/verify.py` per le regressioni. Scegliere una sola patch per la propria copia di lavoro.

| Base Game | Patch | SHA-256 |
| --- | --- | --- |
| `f8cee0995e6b4fecc70d8d8a8e1d4fdfe7d06f03` prima di Trial08 | `Eidolon-08-Trial-Kael.patch`, cumulativa di nove file, inclusi generatore e correzione di atterraggio | `e863e3872536e8fb3787787a771507436eb34975ff7b1f9752cb661a5e125b6e` |
| `e471e00` con Trial08 e correzione di atterraggio già presenti | `Eidolon-08-Trial-Kael-delta.patch` | `907c3838cc7cf4493a2aa9c4df120f99f056406676d8d4f7ed1f4e0359705bec` |

Su Game cloud `863c0e1` servono prima i prerequisiti 08 e la proposta condivisa 00 della consegna iniziale. La firma `Configure(Type, Difficulty, false)` è indispensabile per evitare accrediti di campagna. Solo Integrazione può adottare quella modifica condivisa. Nessuna patch va sovrapposta a una copia che contiene già lo stesso lavoro.

```bash
git apply --check "$PATCH"
git apply "$PATCH"
python3 -B scripts/validate_source.py
python3 -B scripts/create_trial_08.py --validate
python3 -B tests/trial/verify.py
python3 -B tests/trial/verify.py --sanitize
```

**Esito.** Validazione sorgenti e layout riuscita. C++ standalone riuscito anche con ASan e UBSan. Danno rifiutato a 230 ms e letale a 310 ms, lettura ripetuta senza consumo di stamina, rifiuto del secondo giocatore e del pawn sostituito, mantenimento della sconfitta dopo spawn o possesso falliti e nuovo pawn neutro alla ripartenza. Passano contatto e rilascio del muro, i due scontri e il controllo di zero accrediti. Riapplicazione su tre copie temporanee delle basi indicate con identico log standalone.

**Limiti e prossimo passo.** Fixture con servizi di motore, collisioni, controller ed editor sostitutivi. La verifica della dichiarazione BlueprintPure è testuale. Nessuna esecuzione di UHT, creazione di mappa, prova AnimBP, partita, build o packaging. Con 00 compilare il modulo editor QA e controllare il nodo nel Blueprint. In una copia senza la mappa, usare il generatore e poi l’ingresso diretto già previsto.

```bash
"$EDITOR_CMD" "$PWD/Eidolon.uproject" -run=pythonscript -script="$PWD/scripts/create_trial_08.py" -unattended -nullrhi -log
"$EDITOR" "$PWD/Eidolon.uproject" /Game/Eidolon/QA/Trial08 -game -log
```

Dopo la generazione e prima del lancio, assegnare la sottoclasse con il rig nelle impostazioni della mappa di prova. Senza questo passaggio restano i sostituti tecnici. Istruzioni sui comandi e sui punti di interazione in `08-trial.md` e `08-trial-landing.md`.
