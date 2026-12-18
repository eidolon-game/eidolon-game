# 08 · Campagna, consegna funzionale

## Lotto A · Abisso

Proprietario 08, ramo locale `feature/08-campaign-route` da Game `863c0e14770bf5b4361c750bc9a2bda28c209f97` (discendente di `82dc045`). Codice `b82aeb8`. Patch d'integrazione separata `408cfb0` su `feature/08-route-hooks`, per 00 e 17. Nessun push o PR. Il nome del documento evita la sovrapposizione con la PR Game #23 aperta.

Il generatore `scripts/create_route_abyss.py` produce i piani provvisori 22–100. Ogni mappa è sostituibile conservando il nome del pacchetto. Il modulo `Source/Eidolon/Quest/Route/EidolonRouteAbyss*` riusa il GameMode dell'Abisso, i bersagli con controllo di distanza e visibilità, i nemici Arena e i checkpoint della campagna. Le stanze variano per dimensioni, imbocco e passaggi. Restano da realizzare le meccaniche di ciascun bioma e le geometrie definitive. La statua del 70 è un segnaposto. Al 90 la parola della creatura richiede la sconfitta, poi due conferme al segnale centrale registrano memoria e uscita. Al 100 l'uscita cerca CampaignChapter04, fornita dal lotto B. In sua assenza il Custode resta salvato e il gioco segnala la mappa mancante.

Dopo l'applicazione della patch A al modulo, riprodurre da Game su Linux con C++17 e Python 3.

```bash
set -eu
python3 scripts/validate_source.py
python3 -B scripts/create_authored_campaign_maps.py --validate
for suite in abyss_progression route_abyss; do
  c++ -std=c++17 -Wall -Wextra -Werror -pedantic "tests/$suite.cpp" -o "/tmp/$suite"
  "/tmp/$suite"
done
```

Eseguiti con esito positivo il controllo del manifest, i layout 1–21 e 79 impronte aggiuntive, le 100 transizioni della regola Abisso e la prova `tests/route_abyss.cpp` di rifiuto, ripetizione e ripresa dai due stati del 90. Nessuna prova UE o di scrittura su disco di USaveGame. Su UE 5.6 verificare uscita dal 21, collisioni, fallimento spawn, leva al 70, ricarica al 90 e viaggio dopo il Custode. L'entrata del gioco resta ValdrisPrologue con `-EidolonAuthoredCampaign`.

## Lotto B · Dal ritorno a Valdris ai quattro finali

Stessa base e proprietà del lotto A. Modulo `7dc3e30`, innesti `408cfb0` e `6f3dfea`, verifica combinata locale `8eb466a`. Nessuna PR. Il ramo del modulo richiede gli innesti per la compilazione. Le correzioni successive sono indicate nel lotto C. Nessun aggiornamento dello schema 1 o del manifest narrativo.

- In `Source/Eidolon/Quest/Route/EidolonCampaignRoute*` le azioni vengono ricavate da obiettivi, inventario, dialoghi e flag ufficiali. Il GameMode controlla mappa, attore, autorità, portata, linea di vista, evento di sconfitta e destinazione. La porta d'accesso al sottosistema esegue le mutazioni su una copia e ripristina lo stato in memoria se la scrittura fallisce. La durabilità del file durante un'interruzione di alimentazione resta da verificare.
- Il primo dei cento Giganti viene contato nel capitolo 5. Nel capitolo 7 restano 99 uccisioni e nessun XP ripetuto. Il capitolo 8 accetta qualsiasi ordine delle sei città oltre Valdris. Il Titano del 9 libera altri due Giganti. Nel 22 sparizione, varco e ritrovamento sono tre interazioni distinte. Due fondatori senza nome consegnano le chiavi. Il numero di chiavi è una scelta provvisoria.
- Gli incontri opzionali con Edran e gli Eidolon rimangono recuperabili sulle mappe di capitolo fino alla scelta finale. Le stazioni sono segnaposto per il ritorno alle missioni, senza simulare la presenza fisica di Edran a Empyrea. Il diario, il soccorso e la rivelazione di Elyria mantengono le chiavi già presenti. Mappatura provvisoria come in `production/canon-decisions.md`.
- `scripts/create_route_chapters.py` genera 23 set e 100 piani provvisori. Le nove stazioni numerate rappresentano destinazioni temporanee. Tutte le mappe successive sono raggiunte tramite viaggio Unreal. Il ramo degli innesti aggiunge in modo separato l'accesso del modulo a CampaignSubsystem, il controllo dell'accredito di ArenaEnemy, la ripresa in Valdris e i riferimenti in `scripts/create_authored_campaign_maps.py` e `scripts/Package-Windows.ps1`. Verificare questi sei file con 00 e 19 sul bundle principale.
- Prove eseguite su Linux con C++17 in `tests/route_campaign.cpp` e Python in `tests/route_packages.py`. Otto percorsi da una fixture post-Custode, varianti tardive e omissioni, scritture rifiutate, ripresa a ogni azione, tutti i finali e rifiuto di mappe assenti o vuote. I file segnaposto nel test del manifest durano solo per il test. Il comando di build Win64 si arresta su questo host Linux, privo di pwsh e UE. La nuova automazione `Eidolon.Campaign.RouteSerialization` richiede Unreal e verifica in memoria il salvataggio schema 1. Nessuna esecuzione dichiarata.

## Lotto C · Scelte e prove

Ramo dei moduli `feature/08-campaign-route` al commit `75660a2`, ramo dei sei file comuni `feature/08-route-hooks` al commit `318ef39`, assemblaggio di verifica `feature/08-route-fixture` al commit `e453a88`. Stessa base Game del lotto A. Verificato che la differenza fra modulo e assemblaggio riguarda soltanto i sei file proposti per l'integrazione.

Nel capitolo 17, ascolta le tre fazioni e chiedi sostegno a Riven, Iris o Selene. La scelta vale un punto di relazione provvisorio e cambia la stazione da raggiungere nel capitolo 25. I testi di scena IT/EN in `EidolonCampaignRouteText.h` accompagnano i dialoghi ufficiali. Le sette leggi della Scala ora alternano passaggi in ordine, riattivazione di una stazione, combattimento, raccolta in ordine libero e scelta di percorso. I piani multipli di dieci richiedono un boss. Il checkpoint del ritorno alla Gilda riapre il colloquio senza imporre un secondo viaggio al Custode.

Il controllo di `tests/route_campaign.cpp` include tutti i 720 ordini delle sei destinazioni, le tre chiamate di sostegno, le due diramazioni dei 100 piani e la ripresa dopo ogni azione. Sul tree combinato sono passati tutti i 23 eseguibili C++17 con warning come errori, ASan/UBSan sui due nuovi test e i due test Python del manifest. `--require-ue` e la generazione senza `--validate` sono terminati con codice 1 in assenza di UE. Il primo verifica il prerequisito, il secondo incontra il modulo `unreal` mancante.

### Riproduzione

Dalla radice del tree combinato in una copia pulita, adattando il percorso di Tools.

```bash
set -eu
python3 ../eidolon-tools/scripts/validate_project.py .
python3 scripts/validate_source.py
python3 -B scripts/create_authored_campaign_maps.py --validate
python3 -B tests/route_packages.py -v
out=$(mktemp -d)
for src in tests/*.cpp; do
  exe="$out/$(basename "$src" .cpp)"
  c++ -std=c++17 -Wall -Wextra -Werror -pedantic "$src" -o "$exe"
  "$exe"
done
for src in tests/route*.cpp; do
  c++ -std=c++17 -g -fsanitize=address,undefined -fno-sanitize-recover=all "$src" -o "$out/sanitized"
  "$out/sanitized"
done
```

Per 19 su Windows autorizzato con UE 5.6 e PowerShell 7, verificare prima le anomalie LFS dei tre WAV originali in ContentSource/MineBorer/Audio. Lo SHA del contenuto senza filtri coincide con HEAD per tutti e tre, ma il controllo di checkout pulito può fermarsi. Nessuna modifica agli asset. Verificare anche la lunghezza della riga UAT con il percorso locale e i 224 pacchetti.

```powershell
pwsh -NoProfile -File scripts/build/Invoke-StudioWin64.ps1 -EngineRoot "$env:UE_ROOT" -Campaign
```

Pretendere nel report Unreal sia `Eidolon.Campaign.Rules` sia `Eidolon.Campaign.RouteSerialization`. Avviare `Saved/DistributionCampaignPrototype/Windows/Launch-Campaign-Prototype.bat`. Dal piano 21 superare il cancello e interagire alla scala. Nei piani provvisori raggiungere la piastra al centro, avviare lo scontro, poi andare alla piastra di uscita. Al 70 esaminare la leva. Al 90 ascoltare la parola e confermare la memoria. Al 100 raggiungere l'uscita e poi il segnale della Gilda.

Nelle mappe di capitolo raggiungere il numero indicato, usare E o il tasto frontale sinistro del controller. M o R3 alle stazioni opzionali. R o Y ricarica. Al 26 ascoltare l'offerta, vincere contro Aurelion e scegliere al 6 con i tasti 1–4 o la croce direzionale su, destra, giù, sinistra. Ripetere da copie isolate del salvataggio prima della scelta. Verificare il mancato accredito su spawn fallito, morte, bersaglio lontano, ostacolo, ripetizione del segnale e slot non scrivibile. Verificare il ritorno dal menu del sistema con una partita terminata. Prove native ancora da eseguire.

## Lotto D · Ricevute e regressioni QA

Modulo `6048b66d293bf331611cee7295c6a50197a9e0cc`. Innesti invariati a `318ef39d857fdf5f39214116b50a7bfe7d7c32ba`. Verifica sul tree combinato `de597641397a6c0618a618a8d32c83cccff39cb2`. Ripetere i comandi del lotto C. Nessuna issue chiusa.

- Verificata con `git merge-base --is-ancestor` la presenza di `658ed4c` e `06bc2fc` in `863c0e1`. I due file EidolonGameMode.cpp e EidolonCampaignSubsystem.cpp restano invariati. In `tests/route_packages.py` ci sono controlli sul sorgente per #25 e #27 e sui collegamenti di #28. Sono vincolati alle versioni dei metodi nella base.
- `EidolonCampaignRouteInput.h` e `tests/route_input.cpp` impediscono che l'input assegni direttamente una vittoria. Una sconfitta valida richiede proprio l'attore registrato, autorità, stesso mondo e salute esaurita. Il controllo di prossimità esistente verifica anche la linea di vista. La fixture usa la regola di distanza reale e simula visibilità e identità. Il dialogo Arena legacy di #28 resta fuori dal lotto.
- `EidolonCampaignRoute.h` rifiuta stati intermedi contraddittori delle chiavi e della ricerca di Noah. Evita un doppio diario se il giocatore possiede già l'oggetto. La seconda battuta sulla Scala avviene dopo lo sblocco con le chiavi. Il test copre anche un vecchio credito privo di oggetto.
- Risultato finale, 24 eseguibili C++17 riusciti, 3 prove Python e 3 eseguibili aggiuntivi con ASan e UBSan riusciti. Nessuna build Unreal o partita osservata. Restano da verificare ripartenza col file corrotto, marker e ostacoli reali, viaggio fra mappe, salvataggi su disco, compilazione, cook e comandi di gioco.
