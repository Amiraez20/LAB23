# NativeGuard — Lab Anti-Debug JNI Android

## Présentation

Ce projet est une application Android de démonstration illustrant l'intégration d'une couche de défense native en C++ via JNI (Java Native Interface). Il montre comment déplacer des contrôles de sécurité sensibles dans une bibliothèque native compilée avec le NDK Android, où ils sont structurellement moins accessibles à l'analyse statique du bytecode Java.

L'application réalise deux contrôles à l'exécution et adapte son comportement selon l'état de l'environnement détecté.

---

## Objectifs pédagogiques

- Intégrer un contrôle anti-debug dans une bibliothèque native Android
- Comprendre le rôle d'une vérification basée sur `ptrace`
- Comprendre le principe d'une inspection de `/proc/self/maps`
- Remonter un résultat natif vers Java sous forme de booléen
- Adapter le comportement de l'interface Android selon l'état détecté
- Journaliser les événements natifs dans Logcat avec différents niveaux
- Structurer proprement un module JNI défensif dans un projet Android

---

## Architecture du projet

```
NativeGuard/
├── app/
│   └── src/
│       └── main/
│           ├── cpp/
│           │   ├── CMakeLists.txt        ← script de build natif
│           │   └── nativeguard.cpp       ← code C++ : contrôles + fonctions JNI
│           ├── java/com/example/nativeguard/
│           │   ├── MainActivity.java     ← activité principale
│           │   └── NativeGuard.java      ← classe déléguant les appels JNI
│           └── res/layout/
│               └── activity_main.xml     ← interface utilisateur
```

### Flux d'exécution

```
MainActivity.java
    └── NativeGuard.java
            └── checkRuntimeIntegrity()  ← appel JNI
                    └── libnative-guard.so (C++)
                            ├── isProcessTraced()        ← ptrace(PTRACE_TRACEME)
                            └── hasSuspiciousMapping()   ← scan /proc/self/maps
                    └── jboolean → retour à Java
MainActivity adapte l'affichage (vert OK / rouge ALERTE)
```

---

## Prérequis

- Android Studio (version récente)
- NDK, CMake et LLDB installés via le SDK Manager
- Connaissances de base en Java Android, JNI et CMake

---

## Compilation

1. Ouvrir le projet dans Android Studio
2. **File → Sync Project with Gradle Files**
3. Vérifier l'absence d'erreur dans le panneau Build
4. Lancer sur émulateur ou appareil physique via **Run**

---

## Fonctionnement

### Bibliothèque native : `libnative-guard.so`

Construite avec NDK et CMake, elle expose trois fonctions JNI :

| Méthode Java (via NativeGuard) | Fonction C++ | Description |
|---|---|---|
| `checkRuntimeIntegrity()` | `Java_..._checkRuntimeIntegrity` | Contrôle global — retourne `true` si suspect |
| `greetFromNative()` | `Java_..._greetFromNative` | Renvoie une chaîne depuis C++ |
| `computePower(base, exp)` | `Java_..._computePower` | Calcul de `base^exp` en natif |

### Contrôle 1 — Détection de traçage (`isProcessTraced`)

Tente un appel `ptrace(PTRACE_TRACEME, ...)`. Si le processus est déjà supervisé par un débogueur ou un outil d'instrumentation, cet appel échoue et retourne `-1`. C'est un signal d'environnement potentiellement compromis.

**Important :** ce signal est indicatif, pas absolu. Son comportement peut varier selon l'ABI, le mode de lancement et la configuration système.

### Contrôle 2 — Inspection de `/proc/self/maps` (`hasSuspiciousMapping`)

Lit ligne par ligne la cartographie mémoire du processus et recherche les chaînes suivantes :

```
frida, libfrida, gdbserver, dbgserver, xposed, libgdb, magisk, substrate, cydia
```

La présence de l'une de ces chaînes signale un environnement potentiellement instrumenté.

**Important :** une détection par chaîne en clair est contournable. Il s'agit ici d'une démonstration pédagogique, pas d'une protection de production.

### Réponse de l'application

| État détecté | Affichage | Fonctions natives |
|---|---|---|
| Environnement sain | Statut vert + résultats actifs | Activées |
| Environnement suspect | Statut rouge + messages bloqués | Désactivées |

L'utilisateur peut relancer le contrôle à tout moment via le bouton **Relancer le contrôle**.

---

## Journalisation Logcat

Filtrer avec le tag : `RUNTIME_GUARD`

**Exécution normale (Run App) :**
```
I/RUNTIME_GUARD: [C1] Aucune trace active detectee
I/RUNTIME_GUARD: [C2] Aucune signature suspecte dans /proc/self/maps
I/RUNTIME_GUARD: [GUARD] Environnement sain
```

**Exécution en mode debug (Debug App) :**
```
E/RUNTIME_GUARD: [C1] Processus sous surveillance detecte (ptrace refuse)
E/RUNTIME_GUARD: [GUARD] Environnement compromis (traced=1 maps=0)
```

---

## Démonstration vidéo

[Screen_recording_20260502_160959.webm](https://github.com/user-attachments/assets/b67960b8-c797-4a07-9c0a-84ba1ddbad6e)


### Résultat observé dans la démo

L'application affiche le message suivant dès le lancement sur l'émulateur :

```
Statut : environnement suspect detecte
Fonction native desactivee
Calcul bloque
```

Le statut apparaît en **rouge**, et les deux fonctions natives (`greetFromNative` et `computePower`) sont volontairement bloquées par l'application.

### Explication de ce résultat

Ce comportement est **attendu et correct**. Il illustre précisément le fonctionnement du mécanisme défensif implémenté.

L'émulateur Android (AVD) est une machine virtuelle supervisée par l'hyperviseur de la machine hôte. Lorsque le contrôle natif `isProcessTraced()` tente un appel `ptrace(PTRACE_TRACEME, ...)`, cet appel échoue et retourne `-1` car le processus s'exécute déjà dans un environnement de supervision — ce qui est précisément la signature d'un contexte potentiellement contrôlé ou instrumenté.

Du point de vue de la bibliothèque native `libnative-guard.so`, un émulateur et un environnement de débogage actif produisent le même signal : `ptrace` refuse. La réaction défensive est donc déclenchée.

Les messages Logcat correspondants (filtre `RUNTIME_GUARD`) confirment ce diagnostic :

```
E/RUNTIME_GUARD: [C1] Processus sous surveillance detecte (ptrace refuse)
E/RUNTIME_GUARD: [GUARD] Environnement compromis (traced=1 maps=0)
```

<img width="959" height="503" alt="logcatLAB23" src="https://github.com/user-attachments/assets/5d68bef0-b10a-4940-9113-b64f443cc73b" />


### Ce que ce résultat démontre

Ce résultat prouve que la couche défensive native **fonctionne correctement** :

- Le contrôle bas niveau en C++ détecte bien un environnement supervisé.
- Le signal remonte correctement via JNI sous forme de `jboolean` vers Java.
- L'interface adapte son comportement de manière cohérente : statut d'alerte affiché, fonctions sensibles désactivées.
- Aucun crash brutal n'est provoqué — la réponse reste observable et pédagogique.

Sur un appareil physique lancé sans débogueur attaché, `ptrace(PTRACE_TRACEME)` réussit, le contrôle retourne `false`, et l'application affiche le statut vert avec les fonctions actives.

---

## Scénarios de validation

### Scénario A — Exécution sur émulateur (observé dans la démo)
**Action :** lancer l'application via Run sur un émulateur AVD.  
**Résultat obtenu :** statut rouge, fonctions natives désactivées.  
**Explication :** l'émulateur est détecté comme environnement supervisé par le contrôle `ptrace`. C'est un comportement correct — la détection fonctionne.

### Scénario B — Exécution sur appareil physique
**Action :** lancer via Run sur un vrai appareil Android (débogage USB activé, sans session Debug App).  
**Attendu :** statut vert, message `Bonjour depuis le code C++ natif !`, calcul `3^8 = 6561` affiché.  
**Explication :** sur un appareil réel lancé normalement, `ptrace` réussit et aucune signature suspecte n'est présente dans `/proc/self/maps`.

### Scénario C — Exécution en mode Debug App
**Action :** lancer via **Debug App** (icône insecte) depuis Android Studio.  
**Attendu :** statut rouge, fonctions natives désactivées.  
**Explication :** le débogueur LLDB est attaché au processus, ce qui empêche `ptrace(PTRACE_TRACEME)` de réussir — même comportement que sur l'émulateur.

### Scénario D — Comparaison des logs Logcat
**Action :** filtrer Logcat avec le tag `RUNTIME_GUARD` et comparer les sorties entre les scénarios.  
**Objectif :** observer concrètement la différence de signal natif selon le contexte d'exécution, et comprendre que chaque message de log correspond à une branche précise du code C++.

---

## Limites de cette approche

| Limite | Explication |
|---|---|
| Détection imparfaite | Aucun contrôle simple ne couvre tous les vecteurs |
| Faux positifs | Certains environnements de dev peuvent déclencher des signaux inattendus |
| Chaînes en clair | Les signatures `frida`, `xposed`, etc. peuvent être obfusquées par un attaquant |
| Contre-mesures | Un attaquant expérimenté peut hooker `ptrace` ou renommer les bibliothèques |
| Maintenance | Plus les contrôles sont nombreux, plus le code est complexe |

Ce projet illustre une stratégie de **durcissement progressif**, pas une protection absolue.

---

## Bonnes pratiques appliquées

- Contrôles natifs isolés dans des fonctions dédiées (`isProcessTraced`, `hasSuspiciousMapping`)
- API JNI minimale exposée via une classe déléguée (`NativeGuard.java`)
- Décision fonctionnelle laissée côté Java (pas de crash natif brutal)
- Journalisation structurée par niveau (`LOGI`, `LOGW`, `LOGE`)
- Comportement observable et testable sans modifier le code natif

---

## Technologies utilisées

- Android SDK (API 26+)
- Android NDK (C++17)
- CMake 3.22.1+
- JNI (Java Native Interface)
- Bibliothèque Android `log` (`android/log.h`)
- Appel système Linux `ptrace` (`sys/ptrace.h`)
- Pseudo-filesystem `/proc/self/maps`

---
