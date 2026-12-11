# Merles Winterflitzer – die Geschichte: alle Sprechtexte an einer Stelle.
# Erzeugt src/gen_texte.h (fuer das Spiel). Das Sprecher-Fenster (sprecher.py) liest dieselbe Liste.
# Jede Zeile: (Nummer, Sprecher, Szene, Text). Die Aufnahme dazu heisst daten/sprache/SPRnn.RAW.
import os

# Sprecher: Knopf (Schneemann), Pino (Pinguin, Stimme etwas hoeher), Nordwind (Wolke, Stimme etwas tiefer).
# Die Nummern 1-16 sind schon aufgenommen: Text dort nicht mehr aendern, sonst passt die Aufnahme nicht.
SAETZE = [
    # --- Anfang: Knopf am Eissee ---
    (1, "Knopf", "anfang", "Hallo Merle! Ich bin Knopf, der Schneemann vom Eissee."),
    (2, "Knopf", "anfang", "Oh weh, heute Nacht ist etwas Schlimmes passiert! Der Nordwind hat alle Wintersterne vom Himmel gepustet."),
    (3, "Knopf", "anfang", "Ohne die Sterne kann das Polarlicht nicht leuchten. Und dann fällt das Winterfest aus!"),
    (4, "Knopf", "anfang", "Die Sterne liegen jetzt überall verstreut: auf dem Eissee, im Winterwald und am großen Berg."),
    (5, "Knopf", "anfang", "Du bist die schnellste Flitzerin weit und breit. Hilfst du mir, die Sterne einzusammeln?"),
    (6, "Knopf", "anfang", "Fahr durch die Tore, spring über die Brocken und duck dich unter den Leinen durch. Los geht's, Merle!"),
    # --- vor den Strecken ---
    (7, "Knopf", "wald", "Super, Merle! Die ersten Sterne sind gerettet. Jetzt geht's mit dem Schlitten durch den Winterwald!"),
    (8, "Knopf", "abfahrt", "Toll gemacht! Ganz oben am großen Berg funkeln noch viele Sterne. Halt dich gut fest, das wird die große Abfahrt!"),
    (9, "Knopf", "nacht", "Fast geschafft! Bring die Sterne jetzt zum Eissee zurück, damit das Polarlicht wieder leuchten kann."),
    (44, "Knopf", "nacht", "Hörst du die Glöckchen? Da oben fliegt der Weihnachtsmann! Er wartet schon auf seine Sterne."),
    (10, "Knopf", "schatz", "Schau mal, Merle! Der Nordwind hat drei Truhen dagelassen. In einer davon ist die Winterkrone!"),
    (11, "Knopf", "ende", "Du hast es geschafft! Das Polarlicht leuchtet wieder, und das Winterfest kann beginnen. Danke, Merle, du bist eine echte Heldin!"),
    # --- Pino in den Huetten ---
    (12, "Pino", "rechnen", "Hallo Merle! Ich bin Pino. Ein paar Sterne habe ich schon gefunden. Hilfst du mir beim Zählen?"),
    (13, "Pino", "wort", "Da bist du ja wieder! Weißt du, wie diese Sachen heißen? Schreib die Wörter auf!"),
    (14, "Pino", "puzzle", "Oh nein, der Nordwind hat mein Bild durcheinandergewirbelt! Drehst du die Teile wieder richtig?"),
    (15, "Pino", "richtig", "Richtig! Super gemacht!"),
    (16, "Pino", "falsch", "Fast! Probier's nochmal!"),
    # ===== neu dazu =====
    # --- Vorgeschichte in der Nacht ---
    (17, "Nordwind", "prolog", "Huuuuh! Ich bin der Nordwind, der stärkste Wind der ganzen Welt!"),
    (18, "Nordwind", "prolog", "Die Wintersterne funkeln so schön. Die puste ich mir alle weg! Huuuuuuh!"),
    (19, "Knopf", "prolog", "Oh nein, die Sterne! Morgen früh muss ich gleich Merle Bescheid sagen."),
    (37, "Knopf", "prolog", "Und ohne die Sterne findet der Weihnachtsmann heute Nacht nicht den Weg zu den Kindern!"),
    # --- Kristallhoehle ---
    (20, "Pino", "hoehle", "Merle, warte! Ein paar Sterne sind in die Kristallhöhle gerollt. Ich kenne den Weg!"),
    (21, "Knopf", "hoehle", "Pass gut auf! In der Höhle hängen Eiszapfen von der Decke. Duck dich schnell darunter durch!"),
    (22, "Pino", "hoehle", "Und die Kristalle leuchten so schön. Aber nicht dagegen fahren!"),
    # --- Bobbahn ---
    (23, "Knopf", "bob", "Hui, was für eine Abfahrt! Unten im Tal wartet die Bobbahn. Die ist ganz schön kurvig!"),
    (24, "Pino", "bob", "Fahr über die gelben Pfeile, dann wirst du superschnell!"),
    # --- Jagd auf den Nordwind ---
    (25, "Nordwind", "nordwind", "Huuuh! Wer sammelt denn da meine Sterne ein? Die gebe ich nicht mehr her!"),
    (26, "Knopf", "nordwind", "Merle, das ist der Nordwind! Er wirft mit Schneebällen. Weich ihnen aus und hol dir die letzten Sterne!"),
    (27, "Nordwind", "nordwind", "Fang mich doch, wenn du kannst! Huuuuh!"),
    # --- Versoehnung ---
    (28, "Nordwind", "finale", "Puh, du bist ja wirklich schnell, Merle. Ich gebe auf!"),
    (29, "Nordwind", "finale", "Weißt du, ich habe die Sterne nur weggepustet, weil mich nie jemand zum Winterfest eingeladen hat."),
    (30, "Knopf", "finale", "Ach, Nordwind! Dann komm doch einfach mit. Beim Winterfest ist Platz für alle!"),
    (31, "Nordwind", "finale", "Wirklich? Oh, danke! Dann puste ich die Sterne sofort wieder an den Himmel!"),
    # --- Fest ---
    (32, "Pino", "ende", "Und jetzt wird gefeiert! Alle zusammen!"),
    (33, "Nordwind", "ende", "Huuuh! Für dich mache ich das schönste Polarlicht, das es je gab!"),
    # --- Pino, neue Spiele in den Huetten ---
    (34, "Pino", "memory", "Ich habe Karten mit Winterbildern. Findest du immer zwei gleiche?"),
    (35, "Pino", "fang", "Schau mal, es regnet Sterne! Fang so viele, wie du kannst. Aber pass auf die Eiszapfen auf!"),
    (36, "Pino", "melodie", "Ich spiele dir auf meinen Eisglocken etwas vor. Kannst du es nachspielen?"),
    # --- zum Schluss: der Weihnachtsmann kommt ---
    (38, "Weihnachtsmann", "weihnacht", "Ho ho ho! Da sind ja meine Sterne wieder! Jetzt finde ich den Weg zu allen Kindern."),
    (39, "Weihnachtsmann", "weihnacht", "Merle, du hast Weihnachten gerettet. Dafür habe ich ein ganz besonderes Geschenk für dich."),
    (40, "Knopf", "weihnacht", "Ein Geschenk für Merle! Schnell, mach es auf!"),
    (41, "Weihnachtsmann", "weihnacht", "Und dich, Nordwind, brauche ich auch. Du bläst meinen Schlitten ganz schnell durch die Nacht!"),
    (42, "Nordwind", "weihnacht", "Huuuh! Das mache ich gern!"),
    (43, "Weihnachtsmann", "weihnacht", "Frohe Weihnachten, Merle! Ho ho ho!"),
    # --- der Erzaehler: Maerchen-Anfang und -Schluss ---
    (53, "Erzähler", "maerchen", "Es war einmal, hoch oben im Norden, ein glitzernder Eissee. Dort wohnte ein fröhlicher Schneemann namens Knopf."),
    (54, "Erzähler", "maerchen", "Jedes Jahr vor Weihnachten leuchteten über dem Eissee die Wintersterne. Doch in dieser Nacht kam ein kalter Wind auf ..."),
    (55, "Erzähler", "schluss", "Und so wurde es das schönste Winterfest, das der Eissee je gesehen hat."),
    (56, "Erzähler", "schluss", "Und wenn sie nicht geschmolzen sind, dann flitzen sie noch heute."),
    # --- Pino feuert Merle waehrend der Fahrt an ---
    (45, "Pino", "mut_start", "Los geht's, Merle! Ich drück dir ganz fest die Flossen!"),
    (46, "Pino", "mut_start", "Du schaffst das! Ich bin bei dir!"),
    (47, "Pino", "mut_autsch", "Hoppla! Macht nichts, weiter geht's!"),
    (48, "Pino", "mut_autsch", "Nicht aufgeben, Merle! Du bist super!"),
    (49, "Pino", "mut_super", "Wow, das war toll!"),
    (50, "Pino", "mut_super", "Weiter so, Merle!"),
    (51, "Pino", "mut_haelfte", "Schon die Hälfte geschafft! Ich bin so stolz auf dich!"),
    (52, "Pino", "mut_fast", "Gleich hast du es geschafft! Nur noch ein kleines Stück!"),
]

SPRECHER = ["Knopf", "Pino", "Nordwind", "Weihnachtsmann", "Erzähler"]
SZENEN = ["prolog", "anfang", "wald", "hoehle", "abfahrt", "bob", "nacht", "nordwind", "finale", "schatz", "ende", "weihnacht", "maerchen", "schluss",
          "rechnen", "wort", "puzzle", "memory", "fang", "melodie", "richtig", "falsch",
          "mut_start", "mut_autsch", "mut_super", "mut_haelfte", "mut_fast"]

if __name__ == "__main__":
    wurzel = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    with open(os.path.join(wurzel, "src", "gen_texte.h"), "w", encoding="utf-8", newline="\n") as f:
        f.write("/* erzeugt von werkzeug/texte.py - nicht von Hand aendern */\n")
        f.write("enum { " + ", ".join("SZ_" + s.upper() for s in SZENEN) + ", SZ_ANZAHL };\n")
        f.write("typedef struct { int nr, wer, szene; const char *text; } Satz;\n")
        f.write("static const Satz saetze[] = {\n")
        for nr, wer, sz, t in SAETZE:
            t = t.replace("\\", "\\\\").replace('"', '\\"')
            f.write(f'    {{{nr}, {SPRECHER.index(wer)}, SZ_{sz.upper()}, "{t}"}},\n')
        f.write("};\n#define SAETZE_N (int)(sizeof saetze / sizeof saetze[0])\n")
    print("ok", len(SAETZE), "Saetze")
