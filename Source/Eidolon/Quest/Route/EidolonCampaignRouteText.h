#pragma once

#include "EidolonCampaignRoute.h"

namespace EidolonRoute
{
    // Provisional bilingual prompts. Stable event IDs are independent of localization.
    struct Prompt { const char* Id; const char* It; const char* En; };
    inline constexpr Prompt Prompts[] = {
        {"route_guild_door", "Raggiungi la Gilda", "Return to the Guild"},
        {"route_first_giant", "Caccia il primo Gigante", "Hunt the first Giant"},
        {"route_capture", "Segui i mostri fino ai cacciatori", "Follow the monsters to the hunters"},
        {"route_outer_camp", "Esplora il campo oltre la cinta", "Explore the camp beyond the wall"},
        {"route_hunt", "Caccia un Gigante", "Hunt a Giant"},
        {"route_second_wall", "Raggiungi Lucien alla seconda cinta", "Meet Lucien at the second wall"},
        {"route_city_ignareth", "Ignareth", "Ignareth"},
        {"route_city_thalassar", "Thalassar", "Thalassar"},
        {"route_city_nordheim", "Nordheim", "Nordheim"},
        {"route_city_solkar", "Solkar", "Solkar"},
        {"route_city_elyndor", "Elyndor", "Elyndor"},
        {"route_city_aureth", "Aureth", "Aureth"},
        {"route_titan", "Intercetta il Titano", "Intercept the Titan"},
        {"route_fragment_one", "Ferma il Gigante emerso dal Titano", "Stop the Giant emerging from the Titan"},
        {"route_fragment_two", "Difendi il campo dal secondo Gigante", "Defend the camp from the second Giant"},
        {"route_vareth_camp", "Accompagna la bambina al campo", "Escort the child to camp"},
        {"route_observatory", "Osserva la frattura nel cielo", "Watch the rift in the sky"},
        {"route_seven_gods", "Decifra i nomi delle sette divinità", "Decipher the seven gods’ names"},
        {"route_archive_entrance", "Segui Selene e Iris nell'archivio", "Follow Selene and Iris into the archive"},
        {"route_portraits", "Confronta i ritratti", "Compare the portraits"},
        {"route_heart", "Leggi il resoconto dei fondatori", "Read the founders’ account"},
        {"route_erased_names", "Ricostruisci i nomi cancellati", "Trace the erased names"},
        {"route_market", "Porta Noah al mercato", "Take Noah to market"},
        {"route_eternal_aegis", "Ascolta l'Egida Eterna", "Hear the Eternal Aegis"},
        {"route_children_of_dawn", "Ascolta i Figli dell'Alba", "Hear the Children of Dawn"},
        {"route_unbound", "Ascolta i Senza Destino", "Hear the Unbound"},
        {"route_call_riven", "Chiedi aiuto a Riven", "Ask Riven for help"},
        {"route_call_iris", "Chiedi aiuto a Iris", "Ask Iris for help"},
        {"route_call_selene", "Chiedi aiuto a Selene", "Ask Selene for help"},
        {"route_guard_riven", "Copri Riven alle mura", "Cover Riven at the wall"},
        {"route_guard_iris", "Soccorri i feriti con Iris", "Help Iris reach the wounded"},
        {"route_guard_selene", "Proteggi il varco con Selene", "Guard the rift with Selene"},
        {"route_nhalor", "Raggiungi Nhalor", "Meet Nhalor"},
        {"route_survivor", "Scopri chi è tornato", "Find out who has returned"},
        {"route_fracture", "Attraversa la frattura", "Cross the rift"},
        {"route_alternate_family", "Cerca la tua casa nell'Oblio", "Find your home in Oblivion"},
        {"noah_disappeared", "Cerca Noah nella sua stanza", "Look for Noah in his room"},
        {"route_noah_passage", "Segui il ricordo nell'Oblio", "Follow the memory into Oblivion"},
        {"noah_found_in_oblivion", "Raggiungi Noah davanti alla porta", "Find Noah at the door"},
        {"route_key_one", "Affronta il primo fondatore", "Face the first founder"},
        {"route_key_two", "Affronta il secondo fondatore", "Face the second founder"},
        {"route_unlock_stair", "Usa le due chiavi alla Scala", "Use both keys at the Stair"},
        {"route_stair_open", "Entra nella Scala", "Enter the Stair"},
        {"route_trial", "Supera la prova", "Overcome the trial"},
        {"route_elyria", "Raggiungi Elyria", "Meet Elyria"},
        {"route_divine_war", "Affronta gli alleati di Aurelion", "Face Aurelion’s allies"},
        {"route_aurelion", "Affronta Aurelion", "Face Aurelion"},
        {"route_depart", "Prosegui", "Continue"},
        {"route_edran_met", "Ascolta Edran", "Listen to Edran"},
        {"lost_memories", "Recupera il diario di Edran", "Retrieve Edran’s diary"},
        {"route_aid_requested", "Ascolta gli Eidolon", "Hear the Eidolon"},
        {"route_aid_beacon", "Accendi il segnale di ritorno", "Light the return beacon"},
        {"eidolon_aid", "Guida gli Eidolon al sicuro", "Guide the Eidolon to safety"}
    };

    // These are temporary lines at the world markers. The main conversations
    // and epilogues continue to come from the localized campaign manifest.
    inline constexpr Prompt Scenes[] = {
        {"route_guild_door", "Guardia — Il Maestro ti attende. Entra.", "Guard — The Master is waiting. Go in."},
        {"route_capture", "Kael — Li legano vivi. Dove li portano?", "Kael — They’re taking them alive. Where to?"},
        {"route_outer_camp", "Kael — Posso proseguire o fermarmi a parlare con Edran.",
            "Kael — I can press on or stay and speak to Edran."},
        {"route_second_wall", "Lucien — Cento Giganti. Ora guarda oltre la seconda cinta.",
            "Lucien — A hundred Giants. Now look beyond the second wall."},
        {"route_city_ignareth", "Le fucine ai piedi del vulcano battono ancora.", "The forges beneath the volcano still ring."},
        {"route_city_thalassar", "I bastioni sulla scogliera guardano il mare.", "The cliff defences face the sea."},
        {"route_city_nordheim", "Piste di cacciatori solcano la neve in quota.", "Hunters’ tracks cut through the high snow."},
        {"route_city_solkar", "Dietro la fortezza nel deserto scorre una sorgente.", "A spring flows behind the desert fortress."},
        {"route_city_elyndor", "La foresta custodisce gli antichi documenti.", "The forest shelters ancient records."},
        {"route_city_aureth", "Sul palazzo del Consiglio sventola l'Egida.", "The Aegis flies above the Council hall."},
        {"route_vareth_camp", "Kael — Resta qui stanotte. Ti aiuterò a cercarli.", "Kael — Stay here tonight. I’ll help you find them."},
        {"route_observatory", "Una figura alata osserva il Titano precipitare.", "A winged figure watches the Titan fall."},
        {"route_seven_gods", "Aurelion, Veyra, Morveth, Chronar, Ignivar, Elyria, Nhalor.",
            "Aurelion, Veyra, Morveth, Chronar, Ignivar, Elyria, Nhalor."},
        {"route_archive_entrance", "Iris — Piano. Le guardie stanno cambiando turno.", "Iris — Quiet. The watch is changing."},
        {"route_portraits", "Kael — Riconosco questi volti.", "Kael — I know these faces."},
        {"route_heart", "Il sigillo dell'archivio cede. Sotto, un resoconto dei sette fondatori.",
            "The archive seal gives way. Beneath it lies a record of the seven founders."},
        {"route_erased_names", "Nomi cancellati. Eppure Kael riesce a leggerli.", "Erased names. Somehow Kael can read them."},
        {"route_market", "Kael — La Gilda ha salvato Valdris. Nella città che ricordo, Noah non era nato.",
            "Kael — The Guild restored Valdris. In the city I remember, Noah was never born."},
        {"route_eternal_aegis", "Riven — Senza il Cuore, come difenderemo le città?",
            "Riven — Without the Heart, how will we defend the cities?"},
        {"route_children_of_dawn", "Iris — Restituiamo il Cuore. Forse possiamo ancora fare pace.",
            "Iris — Give the Heart back. Perhaps we can still make peace."},
        {"route_unbound", "Selene — Perché qualcuno dovrebbe poter scegliere chi può esistere?",
            "Selene — Why should anyone get to decide who can exist?"},
        {"route_nhalor", "Nhalor — Ascoltami, Kael. Non sono qui per combattere.", "Nhalor — Hear me, Kael. I am not here to fight."},
        {"route_survivor", "Kael — Ti ho accompagnata al campo. La mattina dopo non c'eri più.",
            "Kael — I took you to camp. By morning you were gone."},
        {"route_fracture", "Oltre la frattura, una Valdris in rovina.", "Beyond the rift, a ruined Valdris."},
        {"route_alternate_family", "Elara — Ti ho perso il giorno della tua prima discesa.",
            "Elara — I lost you the day of your first descent."},
        {"route_noah_passage", "Kael — La stanza è vuota. Io però mi ricordo di te.",
            "Kael — The room is empty. But I remember you."},
        {"noah_found_in_oblivion", "Davanti alla porta deserta, un bambino piange.",
            "A child is crying on the deserted doorstep."},
        {"route_elyria", "Elyria — Prima di noi c'era l'Origine.", "Elyria — Before us there was the Origin."},
        {"route_guard_riven", "Riven — Qui reggiamo noi. Raggiungi Aurelion.", "Riven — We’ll hold the line. Go after Aurelion."},
        {"route_guard_iris", "Iris — I feriti sono al sicuro. Vai.", "Iris — The wounded are safe. Go."},
        {"route_guard_selene", "Selene — Il varco è libero. Corri!", "Selene — The way is clear. Run!"}
    };

    inline const char* MarkerLine(const Step& Action, bool Italian)
    {
        for (const auto& Scene : Scenes)
            if (Action.Id == Scene.Id) return Italian ? Scene.It : Scene.En;
        return "";
    }

    // Names guide the player to the other person in a conversation even
    // when the current line is Kael's reply. Never use translations as IDs.
    inline const char* DialogueCue(int Chapter, const Step& Action, bool Italian)
    {
        const auto* Entry = FindAnchor(Chapter, Action.Id);
        if (!Entry) return "";
        const std::string_view Tag = Entry->Tag;
        if (Tag == "route_target_aldren") return "Aldren";
        if (Tag == "route_target_lucien") return "Lucien";
        if (Tag == "route_target_iris") return "Iris";
        if (Tag == "route_target_selene") return "Selene";
        if (Tag == "route_target_riven") return "Riven";
        if (Tag == "route_target_noah") return "Noah";
        if (Tag == "route_target_nhalor") return "Nhalor";
        if (Tag == "route_target_elara") return "Elara";
        if (Tag == "route_target_elyria") return "Elyria";
        if (Tag == "route_target_aurelion") return "Aurelion";
        if (Tag == "route_target_vareth_child") return Italian ? "Bambina di Vareth" : "Girl from Vareth";
        if (Tag == "route_target_researcher") return Italian ? "Ricercatore" : "Researcher";
        if (Tag == "route_target_adventurer") return Italian ? "Avventuriero" : "Adventurer";
        // Some conversations are anchored to a place or record, not a speaker.
        if (Tag == "route_target_hunters") return Italian ? "Cacciatori" : "Hunters";
        if (Tag == "route_target_aureth") return Italian ? "Ascolta ad Aureth" : "Listen in Aureth";
        if (Tag == "route_target_vareth_camp") return Italian ? "Campo di Vareth" : "Vareth camp";
        if (Tag == "route_target_observatory") return Italian ? "Osservatorio" : "Observatory";
        if (Tag == "route_target_heart_record") return Italian ? "Resoconto dell'archivio" : "Archive record";
        if (Tag == "route_target_erased_names") return Italian ? "Nomi cancellati" : "Erased names";
        if (Tag == "route_target_fracture") return Italian ? "Frattura" : "Rift";
        if (Tag == "route_target_stair_gate") return Italian ? "Ingresso della Scala" : "Stair entrance";
        if (Tag == "route_target_battlefield") return Italian ? "Campo di battaglia" : "Battlefield";
        return Italian ? "Ascolta" : "Listen";
    }

    inline const char* Caption(const Step& Action, bool Italian)
    {
        if (Action.Kind == Input::Dialogue) return Italian ? "Ascolta" : "Listen";
        if (Action.Kind == Input::Ending) return Italian ? "Scegli il finale" : "Choose the ending";
        if (Action.Id == "route_trial" || Action.Id.find("route_mark_") == 0)
        {
            if (Action.Ordinal % 10 == 0) return Italian ? "Sconfiggi il custode della prova" : "Defeat the trial guardian";
            switch (TrialLaw(Action.Ordinal))
            {
                case Law::Time: return Italian ? "Tempo · segui le due ore" : "Time · trace both hours";
                case Law::Memory: return Italian ? "Memoria · ricostruisci la sequenza" : "Memory · retrace your steps";
                case Law::Life: return Italian ? "Vita · proteggi il germoglio" : "Life · defend the seedling";
                case Law::Death: return Italian ? "Morte · ferma il Titano" : "Death · halt the Titan";
                case Law::Matter: return Italian ? "Materia · riunisci i frammenti" : "Matter · join the fragments";
                case Law::Will: return Italian ? "Volontà · scegli 2 o 5" : "Will · choose 2 or 5";
                case Law::Fate: return Italian ? "Destino · raggiungi il sigillo" : "Fate · find the seal";
            }
        }
        for (const auto& Entry : Prompts)
            if (Action.Id == Entry.Id) return Italian ? Entry.It : Entry.En;
        return "";
    }
}
