# JojoSwap

GTA 6 mod that replaces Jason with Jotaro and Lucia with DIO.

![Jotaro and DIO](https://raw.githubusercontent.com/Voidlax/JojoSwap/main/docs/jotaro-dio.jpg)

The models and voices are from All Star Battle R and Eyes of Heaven. They talk in Japanese and there are English subtitles. Cutscenes still use the original voices.

Jason and Lucia are also renamed to Jotaro and DIO in the subtitles, the menus and the phone, and a lot of the mission descriptions are rewritten. This only works with the game in English.

Jotaro has 10 outfits (Part 3 and 4) and DIO has 12 (Part 1, Part 3 and Heaven Ascension).

Since 0.9.1 Cal is Kakyoin, and since 0.9.4 almost everyone else from the story is a JoJo character too, some of them are Stands. I'm not saying who because of spoilers. They have the models, names and phone pictures but keep their normal voices. Jason's car also has a new plate.

This is a beta. I've only played it in chapter 1, I don't know what happens after that or when you play as Lucia. Back up your saves.

## Requirements

- GTA VI 1.0.2.1 on Vodka Continued (I use 1.1.5) or Darner
- [VISE](https://github.com/0x000NULL/vicehook/releases) 1.1.0 with `vise-vfs.asi` and `vise-textures.asi`, on Darner 1.2.5 or newer

## Install

Copy `plugins` and `mods` from the zip to your Vodka or Darner folder.

Jotaro is in Jason's wardrobe, under jackets. Lucia is DIO as soon as you load the game. To change her outfit or turn her off edit `plugins\JojoSwap.ini`, it's created the first time you start the game. The volume, subtitles and names are in there too, and `cast = off` brings the normal side characters back.

## Uninstall

Put Jason's normal clothes back on and save. Then delete everything called JojoSwap from `plugins`, and the `jojo` folders from `mods\stream` and `mods\textures`.

## Bugs

- DIO is as tall as Lucia
- hats don't show up on either of them
- sometimes a random NPC wears a piece of Jotaro's outfit
- one of the side characters still has a small piece of his own clothes showing
- I haven't seen the new characters in a cutscene yet

If it crashes, open an issue and attach `vise.log`. Your Windows username is in that file so remove it first.

## Building

Visual Studio 2022 and CMake, then run `b.sh` in Git Bash. The models, textures and sounds are not in the repo, get them from the release.

## Credits

- Hirohiko Araki for JoJo
- CyberConnect2 and Bandai Namco for the models, textures and voices
- [VISE / ViceHook](https://github.com/0x000NULL/vicehook) by Ethan Aldrich
- Modmee, the wardrobe code is based on theirs (GPL-3.0, so this mod is too)
- Kerosene by nvianin and arcalone
- GTA VI NativeDB (CC BY 4.0)
- Clairikus for the wardrobe natives
- [Poppins](https://github.com/itfoundry/Poppins) font

Licenses are in `licenses` and `SDK`.
