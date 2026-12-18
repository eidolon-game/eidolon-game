# 08 · Verifica dei tag nelle mappe dei capitoli 4–26

17 dicembre 2026. Responsabile 08, ramo locale `feature/08-route-authoring` da Game F `3b830826a77357aa3192253e2638f831540453db`. Script e test `49ef56598fb74b556693c3fe0753e3f85b743bfb`. Nessun nuovo innesto. Generatori, dati del gioco, prologo, runtime, script Win64 e manifest di packaging sono rimasti invariati.

## Dal sorgente all'attore

`scripts/route_authoring.py` legge il generatore F e riusa `read_anchors`, `station_tags`, `position`, `validate` e le sue costanti. L'unica fonte delle assegnazioni rimane `Source/Eidolon/Quest/Route/EidolonRouteAnchors.inl`. Il piano è un risultato di verifica. Non viene installato nel gioco e non sostituisce `Saved/EidolonAuthoredMaps.json`.

Per ogni capitolo sono riportati il pacchetto, la classe GameMode, i nove TargetPoint di stazione e lo spawn, con i tag e le coordinate previste in centimetri. Le 100 azioni distinte producono 232 riferimenti considerando le azioni ricorrenti. Più azioni possono usare lo stesso ruolo, per un totale di 165 assegnazioni di ruolo. Le 232 righe descrivono le associazioni disponibili all'authoring. Gli effettivi prerequisiti di gioco si applicano ancora.

| Capitolo | Interazione | Punto | Tag di stazione | Tag di ruolo |
| --- | --- | ---: | --- | --- |
| 17 | Riven | 2 | `route_1` | `route_target_riven` |
| 17 | Selene | 4 | `route_3` | `route_target_selene` |
| 26 | Offerta di Aurelion e risposta | 4 | `route_3` | `route_target_aurelion` |
| 26 | Combattimento | 1 | `route_0` | `route_target_final_battle` |
| 26 | Scelta fra gli epiloghi sbloccati | 6 | `route_5` | `route_target_origin` |

## Prova senza Unreal

Da Game su Linux, eseguire in Bash.

```bash
set -euo pipefail
out=$(mktemp -d)
python3 -B scripts/route_authoring.py --dry-run
python3 -B scripts/route_authoring.py --dry-run --json > "$out/piano.json"
python3 -B scripts/route_authoring.py --dry-run --inventory "$out/piano.json" --json > "$out/ripetizione.json"
python3 -B scripts/route_authoring.py --check "$out/piano.json" --json > "$out/verificato.json"
cmp "$out/piano.json" "$out/ripetizione.json"
cmp "$out/piano.json" "$out/verificato.json"
sha256sum "$out/piano.json"
python3 scripts/validate_source.py
python3 -B scripts/create_authored_campaign_maps.py --validate
python3 -B tests/route_authoring_checks.py -v
python3 -B tests/route_packages.py -v
python3 -B tests/continuity/run.py
```

Con `--inventory` si può fornire un inventario sorgente completo come `dati/sorgente.json` della consegna. Lo schema 1 di authoring contiene `kind=route_chapter_source`, i 23 elementi di `chapters` nell'ordine di generazione, `package`, `game_mode` e la lista `actors` con `id`, `class` e `tags`. Un capitolo con i soli tag di stazione e spawn può ricevere i ruoli in una copia in memoria. Un capitolo già completo rimane invariato. Un'assegnazione parziale viene rifiutata. I metadati e i tag estranei sono conservati. Le chiavi JSON duplicate, le stazioni mancanti, i ruoli doppi anche con maiuscole diverse, le classi incompatibili, gli attori solo editor e i ruoli scambiati bloccano la verifica. La modalità `--check` accetta soltanto il piano completo e non aggiunge tag. Gli estratti per singolo capitolo sono destinati alla consultazione.

Eseguiti con Python 3.12.14. Le tre uscite e quella ottenuta dall'inventario sorgente sono identiche, SHA-256 `5eba96ee1f78d7d69f37abbbbe8117c7ffccd93ae30744d0edf96c7e1bcc7569`. Otto prove di authoring e sei prove di packaging riuscite. I test eseguono `create_route_chapters.build` sui 23 capitoli con un editor simulato e confrontano le chiamate che assegnano coordinate e tag con il piano. Il lettore è stato provato con questi attori simulati e con casi corrotti. Sono riusciti anche i validatori e i quattro percorsi di continuità standalone.

## Verifica delle mappe generate riservata a 00 e 19

Una copia pulita con gli innesti del lotto F è necessaria per la generazione standard. Il generatore rifiuta le mappe preesistenti. Mantenere intatte le copie di lavoro e usare il flusso Win64 approvato. Dopo la generazione di `Saved/EidolonAuthoredMaps.json` e dei pacchetti, il controllo seguente può essere eseguito nella stessa copia di prova in un nuovo processo UnrealEditor-Cmd. Evitare un editor interattivo con modifiche aperte, dato che il comando cambia il mondo caricato.

```powershell
$cmd = Join-Path $env:UE_ROOT 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$project = (Resolve-Path 'Eidolon.uproject').Path
$script = (Resolve-Path 'scripts/audit_route_chapters_ue.py').Path
$log = Join-Path $env:TEMP ("eidolon-targets-" + [guid]::NewGuid().ToString() + ".log")
& $cmd $project '-run=pythonscript' "-script=$script" -unattended -nop4 -nullrhi -nosplash -stdout -FullStdOutLogOutput 2>&1 | Tee-Object -FilePath $log
if ($LASTEXITCODE -ne 0 -or !(Select-String -LiteralPath $log -SimpleMatch 'EIDOLON_ROUTE_ACTORS_VERIFIED=23' -Quiet)) {
    throw "Verifica incompleta. Consultare $log"
}
```

`scripts/audit_route_chapters_ue.py` verifica la lista dei capitoli e i rispettivi file prima di caricarli. Legge soltanto le 23 mappe identificate dal generatore. Controlla identità del mondo, GameMode, classe, unicità dei tag su tutti gli attori e corrispondenza tra stazione e ruolo. Non salva le mappe e non corregge automaticamente anomalie. La verifica dei tag non certifica collisioni, accessibilità, autorità a runtime, cook o gameplay. Le prove ai punti 2, 4 e 6 sono in `docs/handoff/08-scene-targets.md`.

**Blocco osservato**. Questo host non dispone di Unreal, del modulo Python `unreal`, delle mappe o del manifest generato. Sia il controllo UE obbligatorio sia l'avvio diretto del lettore fuori da UE sono terminati con stato 1. Nessuna mappa binaria rigenerata, modificata o verificata in engine.
