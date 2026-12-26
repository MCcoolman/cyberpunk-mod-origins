// Turns an origin into the text that players see

public abstract class ModOriginText {

  // Empty if there is nothing to show
  public final static func Describe(info: ModOriginInfo, settings: ref<ModOriginsSettings>, separator: String, maxChanges: Int32) -> String {
    let german: Bool = ModOriginText.IsGerman();
    let origin: String = ModOriginText.Origin(info, settings, german);
    let changes: String = settings.showChanges ? ModOriginText.Changes(info.changedBy, maxChanges, german) : "";

    if Equals(origin, "") {
      return changes;
    }
    if Equals(changes, "") {
      return origin;
    }
    return origin + separator + changes;
  }

  private final static func Origin(info: ModOriginInfo, settings: ref<ModOriginsSettings>, german: Bool) -> String {
    switch info.status {
      case ModOriginStatus.Vanilla:
        return settings.showVanilla ? (german ? "Basisspiel" : "Base game") : "";
      case ModOriginStatus.Certain:
        return "Mod: " + ModOriginText.ModName(info, settings);
      case ModOriginStatus.Probable:
        return (german ? "Mod: vermutlich " : "Mod: probably ") + ModOriginText.ModName(info, settings);
      default:
        return german ? "Mod: nicht erkannt" : "Mod: not identified";
    }
  }

  private final static func ModName(info: ModOriginInfo, settings: ref<ModOriginsSettings>) -> String {
    let id: String = ToString(info.nexusId);
    // Mods without a usable name are already called "Nexus mod <ID>"
    if !settings.showNexusId || info.nexusId == 0u || StrContains(info.modName, id) {
      return info.modName;
    }
    return info.modName + " (Nexus " + id + ")";
  }

  private final static func Changes(mods: array<String>, maxChanges: Int32, german: Bool) -> String {
    let count: Int32 = ArraySize(mods);
    if count == 0 {
      return "";
    }

    let shown: Int32 = Min(count, maxChanges);
    let text: String = german ? "Geändert durch: " : "Changed by: ";
    let i: Int32 = 0;
    while i < shown {
      text += (i > 0 ? ", " : "") + mods[i];
      i += 1;
    }
    if count > shown {
      text += (german ? " und " : " and ") + ToString(count - shown) + (german ? " weitere" : " more");
    }
    return text;
  }

  private final static func IsGerman() -> Bool {
    let settings: ref<UserSettings> = GameInstance.GetSettingsSystem(GetGameInstance());
    let language: ref<ConfigVarListName> = settings.GetVar(n"/language", n"OnScreen") as ConfigVarListName;
    return IsDefined(language) && Equals(language.GetValue(), n"de-de");
  }
}

public abstract class ModOriginWidget {

  // One text in the style of the game. Starts out hidden.
  public final static func Create(parent: wref<inkCompoundWidget>, fontSize: Int32, fontSizeStyle: CName) -> ref<inkText> {
    let text: ref<inkText> = new inkText();
    text.SetName(n"modOrigin");
    text.SetStyle(r"base\\gameplay\\gui\\common\\main_colors.inkstyle");
    text.SetFontFamily("base\\gameplay\\gui\\fonts\\raj\\raj.inkfontfamily");
    text.SetFontStyle(n"Medium");
    text.SetFontSize(fontSize);
    text.BindProperty(n"fontSize", fontSizeStyle);
    text.BindProperty(n"tintColor", n"MainColors.Blue");
    text.SetOpacity(0.8);
    text.SetFitToContent(true);
    text.SetHAlign(inkEHorizontalAlign.Left);
    text.SetVAlign(inkEVerticalAlign.Top);
    text.SetAffectsLayoutWhenHidden(false);
    text.SetVisible(false);
    text.Reparent(parent);
    return text;
  }

  public final static func SetText(widget: wref<inkText>, text: String) -> Void {
    if NotEquals(text, "") {
      widget.SetText(text);
    }
    widget.SetVisible(NotEquals(text, ""));
  }
}
