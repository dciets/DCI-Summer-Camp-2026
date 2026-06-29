PRAGMA foreign_keys = ON;

CREATE TABLE activities (
  id          INTEGER PRIMARY KEY,
  day         TEXT NOT NULL,
  time        TEXT NOT NULL,
  name        TEXT NOT NULL,
  location    TEXT NOT NULL,
  capacity    INTEGER NOT NULL,
  isCancelled INTEGER NOT NULL DEFAULT 0
);

CREATE TABLE remarks (
  id         INTEGER PRIMARY KEY,
  activityId INTEGER NOT NULL REFERENCES activities(id),
  author     TEXT NOT NULL,
  content    TEXT NOT NULL,
  isInternal INTEGER NOT NULL DEFAULT 0
);

INSERT INTO activities (id, day, time, name, location, capacity, isCancelled) VALUES
  (1, 'Lundi',    '09:00', 'Atelier d''écriture — Journal de bord', 'Pavillon principal', 24, 0),
  (2, 'Lundi',    '11:00', 'Cinéma — courts métrages québécois',    'Salle Boréale',      40, 0),
  (3, 'Lundi',    '14:00', 'Tournoi d''échecs amical',              'Salle des jeux',     16, 0),
  (4, 'Mardi',    '09:30', 'Initiation à la cryptographie',         'Laboratoire B',      20, 0),
  (5, 'Mardi',    '13:00', 'Tir à l''arc — ANNULÉ',                 'Terrain extérieur',  18, 1),
  (6, 'Mardi',    '15:00', 'Bricolage de fanions de cabane',        'Atelier d''art',     22, 0),
  (7, 'Mercredi', '10:00', 'Conférence — Sécurité informatique',    'Auditorium Polaris', 80, 0),
  (8, 'Mercredi', '14:00', 'Cuisine — biscuits aux pépites',        'Cantine',            18, 0),
  (9, 'Jeudi',    '09:00', 'Randonnée en forêt — ANNULÉ',           'Sentier du lac',     30, 1),
  (10,'Jeudi',    '11:30', 'Atelier photo nature — ANNULÉ',         'Belvédère nord',     14, 1),
  (11,'Jeudi',    '15:00', 'Jeux de société coopératifs',           'Salle des jeux',     20, 0);

INSERT INTO remarks (id, activityId, author, content, isInternal) VALUES
  ( 1, 1, 'Geneviève (animatrice)',       'Pensez à apporter un crayon. Voir les remarques internes du responsable pour la liste du matériel à risque.', 0),
  ( 2, 2, 'Équipe logistique',            'La projection commence à 11h pile — fermeture des portes à 11h05.',                                           0),
  ( 3, 3, 'Karim (responsable jeux)',     'Échiquiers fournis. Niveau débutant bienvenu.',                                                               0),
  ( 4, 4, 'Camille (animatrice crypto)',  'Apporter une feuille de papier et un crayon. Aucun ordinateur requis.',                                       0),
  ( 5, 5, 'Responsable sécurité',         'Activité annulée pour la journée. Voir la remarque interne pour les détails.',                                0),
  ( 6, 6, 'Atelier d''art',               'Tissu et ciseaux fournis. Tenue qui peut se salir recommandée.',                                              0),
  ( 7, 7, 'Équipe événements',            'La conférence sera enregistrée. Arrivée 10 minutes avant l''heure.',                                          0),
  ( 8, 8, 'Cuisine du camp',              'Mentionner toute allergie au responsable avant de commencer.',                                                0),
  -- Internal comments.
  ( 9, 1, 'Geneviève (animatrice)',       'Cacher la boîte de crayons exacto avant la session — les jeunes ne devraient pas y toucher.',                 1),
  (10, 5, 'Responsable sécurité',         'Orages annoncés tout l''après-midi, sécuriser le matériel de tir avant 13h.',                                 1),
  (11, 7, 'Équipe événements',            'Filer le micro de rechange à Polaris, celui de la salle principale grésille encore.',                         1),
  (12, 2, 'Équipe logistique',            'DCI{m3730c4pr1c13u53m4150nc0n71nu3_29caf019446e}',                                                            1),
  (13, 3, 'Karim (responsable jeux)',     'Doubler le café pour les responsables — la session de 14h va être longue.',                                   1),
  (14, 6, 'Atelier d''art',               'Garder les ciseaux à bouts ronds, ranger les autres dans le tiroir à clé.',                                   1),
  (15, 8, 'Cuisine du camp',              'Allergie noix confirmée pour deux campeurs — recette adaptée prévue.',                                        1);
