## System

- lancer un processus (system et popen sont interdits, une vraie API Process est un gros sujet);
- charger une bibliothèque (dlopen) : voir Plugin;
- les signaux;
- la limite mémoire d'un conteneur.

## FileSystem

- la surveillance de fichiers (inotify).

## Reflection

Ce que j'attends : une bibliothèque de réflexion moderne et polyvalente, statique et dynamique, de la classe de RTTR
et refl-cpp, et de la réflexion des moteurs de jeu (l'Unreal Header Tool d'UE5, `Reflect` de Bevy, la sérialisation
et l'inspecteur d'Unity) : une seule description d'un type sert à tous les outils qui en ont besoin.

À quoi elle sert :
- l'ECS d'un moteur de jeu (RSEngine) : des composants décrits une fois, puis stockés, copiés, sauvegardés et affichés;
- le scripting : lire et écrire des champs, appeler des fonctions par leur nom, depuis un script ou une console;
- un éditeur : un inspecteur ou un menu de réglages généré, avec les bornes, infobulles et drapeaux de chaque champ;
- la sérialisation : sauvegarder et charger n'importe quel type décrit, en binaire ou en JSON, avec des versions;
- le RPC et la réplication réseau : appeler une fonction ou envoyer une valeur par son identifiant;
- des outils : comparer, copier, hacher ou afficher n'importe quelle valeur décrite.

Ce qu'elle contient :
- inspirée de `RSEngine/Core/Reflect.hpp`, mais générique : rien de propre au moteur (pas d'`EntityId`, d'`AssetHandle` ni de `Vec3` en dur);
- statique (à la compilation, sans coût) :
  - décrire une struct et ses champs (nom, type, accès), un enum et ses valeurs (nom ↔ valeur);
  - la déclaration par macro (`NVLIB_REFLECT`, `NVLIB_FIELD`) ou par une fonction trouvée par ADL, puis la réflexion statique de C++26 (P2996) quand GCC l'aura;
  - un parcours des champs à la compilation (`forEachField`), avec leurs attributs;
  - des attributs : bornes, infobulle, drapeaux (caché, lecture seule, non sérialisé, redémarrage requis), plus des attributs propres au projet;
- dynamique (à l'exécution, par un registre) :
  - un `TypeId` stable entre deux exécutions (le hash du nom calculé à la compilation, avec Hash), puisque la RTTI est interdite;
  - `TypeInfo`, `FieldInfo` : la description d'un type et de ses champs, trouvée par identifiant ou par nom;
  - les opérations sur un type effacé (construire, détruire, copier, déplacer), un objet typé qui possède sa valeur (`TypedObject`) et une référence qui ne la possède pas;
  - les méthodes et les constructeurs appelés par leur nom avec des arguments effacés (scripting, RPC);
  - l'héritage : les bases d'un type, et la conversion d'une référence le long de ces bases;
  - un `TypeRegistry` que l'application possède (pas de registre global) : chercher par identifiant ou par nom, tout lister, attacher des données à un type (les opérations des composants d'un ECS, par exemple);
  - des types de base extensibles : chaque projet enregistre les siens (`Maths::Vector`, ses handles, ses identifiants d'entité);
  - les versions d'un type et la migration des anciennes données.

## Plugin

Ce que j'attends : une bibliothèque de plugins moderne, polyvalente et pratique, dans l'esprit des modules et du Live
Coding d'Unreal, de GDExtension de Godot, des plugins de Qt et de cr.h pour le hot reload.

À quoi elle sert :
- étendre une application : mods, outils d'éditeur, importeurs, renderers ou backends livrés en bibliothèques partagées;
- le hot reload : modifier le code du jeu ou d'un outil et le voir sans redémarrer l'application;
- les fonctionnalités optionnelles : ne charger un module que si le système ou l'utilisateur le demande.

Ce qu'elle contient :
- charger et décharger une bibliothèque partagée (`dlopen`, `LoadLibrary`) et y trouver ses symboles, sans exception;
- une interface entre l'application et ses plugins : un point d'entrée en ABI C, le nom et la version du plugin, et la version de l'interface avec laquelle il a été compilé, refusé s'il ne correspond pas;
- le cycle de vie : charger, initialiser, arrêter, décharger, dans l'ordre des dépendances entre plugins;
- la découverte : les plugins d'un dossier, avec leur description;
- le hot reload : surveiller le fichier d'un plugin (avec FileSystem), le copier avant de le charger pour pouvoir le recompiler, le recharger pendant que l'application tourne, et garder son état d'un chargement à l'autre (avec Reflection et Serializer);
- un rechargement sûr : un plugin qui échoue à se charger ou à s'initialiser laisse tourner la version précédente.

## Parser

- les fichiers de réponse @args.txt
- la syntaxe Windows /flag
- argv en UTF-16 sous Windows (avec le support Windows de System)
- la génération automatique par réflexion (C++26).

## Log

- la mise en forme différée façon Quill
- syslog/journald et le journal d'événements Windows
- les sinks réseau
- la compression des fichiers après rotation
- la limitation de débit (« un message tous les N »)
- un gestionnaire de crash.

## Crypto


## Hash

- des hachages rapides non cryptographiques : FNV-1a, wyhash, CRC32;
- `hashCombine()`;
- le hachage de chaînes à la compilation (`"player"_hash`).

## Binary

- `BinaryWriter` et `BinaryReader`;
- l'ordre des octets (endianness);
- les entiers à taille variable (varint);
- les formats versionnés (sauvegardes, paquets réseau, assets).

## Event

- `Signal` et `Slot`;
- `EventBus`;
- `Delegate`;
- des connexions qui se déconnectent toutes seules (RAII).
