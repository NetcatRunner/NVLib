## System

- lancer un processus (system et popen sont interdits, une vraie API Process est un gros sujet);
- charger une bibliothèque (dlopen);
- les signaux;
- la surveillance de fichiers (inotify);
- la limite mémoire d'un conteneur.

## Reflection

- inspirée de `RSEngine/Core/Reflect.hpp`, mais générique : rien de propre au moteur (pas d'`EntityId`, d'`AssetHandle` ni de `Vec3` en dur);
- décrire une struct et ses champs (nom, type, accès), un enum et ses valeurs (nom ↔ valeur);
- un `TypeId` stable entre deux exécutions (le hash du nom calculé à la compilation, avec Hash), puisque la RTTI est interdite;
- la déclaration par macro (`NVLIB_REFLECT`, `NVLIB_FIELD`) ou par une fonction trouvée par ADL, puis la réflexion statique de C++26 (P2996) quand GCC l'aura;
- des types de base extensibles : chaque projet enregistre les siens (`Maths::Vector`, ses handles, ses identifiants d'entité);
- des attributs : bornes, infobulle, drapeaux (caché, lecture seule, non sérialisé, redémarrage requis), plus des attributs propres au projet;
- un parcours à la compilation (`forEachField`, sans coût) et à l'exécution (`TypeInfo`, `FieldInfo`);
- les opérations sur un type effacé (construire, détruire, copier, déplacer), un objet typé qui possède sa valeur (`TypedObject`) et une référence qui ne la possède pas;
- un `TypeRegistry` que l'application possède (pas de registre global) : chercher par identifiant ou par nom, tout lister, attacher des données à un type (les opérations des composants d'un ECS, par exemple);
- les versions d'un type et la migration des anciennes données;
- par-dessus : la sérialisation automatique en JSON et en binaire (avec Binary), un inspecteur ou un menu de réglages généré, les composants d'un ECS, la réplication réseau;
- plus tard : les méthodes (appel par nom, pour un script ou une console) et l'héritage.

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
