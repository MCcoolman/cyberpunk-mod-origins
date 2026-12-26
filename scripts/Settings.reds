// Options. With the Mod Settings mod installed, players can change them in the game menu.
// Without it, the values below apply.

public class ModOriginsSettings extends ScriptableSystem {

  @runtimeProperty("ModSettings.mod", "Where Is This From?")
  @runtimeProperty("ModSettings.category", "Show origin for")
  @runtimeProperty("ModSettings.category.order", "1")
  @runtimeProperty("ModSettings.displayName", "Items")
  @runtimeProperty("ModSettings.description", "Show the mod in the tooltips of weapons, clothing, cyberware, quickhacks and other items.")
  public let showItems: Bool = true;

  @runtimeProperty("ModSettings.mod", "Where Is This From?")
  @runtimeProperty("ModSettings.category", "Show origin for")
  @runtimeProperty("ModSettings.category.order", "1")
  @runtimeProperty("ModSettings.displayName", "Vehicles")
  @runtimeProperty("ModSettings.description", "Show the mod of the selected vehicle when you call a vehicle.")
  public let showVehicles: Bool = true;

  @runtimeProperty("ModSettings.mod", "Where Is This From?")
  @runtimeProperty("ModSettings.category", "Show origin for")
  @runtimeProperty("ModSettings.category.order", "1")
  @runtimeProperty("ModSettings.displayName", "Base game content")
  @runtimeProperty("ModSettings.description", "Also label items and vehicles that belong to the base game or Phantom Liberty.")
  public let showVanilla: Bool = false;

  @runtimeProperty("ModSettings.mod", "Where Is This From?")
  @runtimeProperty("ModSettings.category", "Details")
  @runtimeProperty("ModSettings.category.order", "2")
  @runtimeProperty("ModSettings.displayName", "Nexus Mods ID")
  @runtimeProperty("ModSettings.description", "Show the number of the mod page on Nexus Mods.")
  public let showNexusId: Bool = true;

  @runtimeProperty("ModSettings.mod", "Where Is This From?")
  @runtimeProperty("ModSettings.category", "Details")
  @runtimeProperty("ModSettings.category.order", "2")
  @runtimeProperty("ModSettings.displayName", "Changes by other mods")
  @runtimeProperty("ModSettings.description", "Show which other mods change the item or vehicle.")
  public let showChanges: Bool = true;

  public final static func Get() -> ref<ModOriginsSettings> {
    return GameInstance.GetScriptableSystemsContainer(GetGameInstance()).Get(n"ModOriginsSettings") as ModOriginsSettings;
  }

  public func OnAttach() -> Void {
    ModOriginsSettings_Register(this);
  }

  public func OnDetach() -> Void {
    ModOriginsSettings_Unregister(this);
  }
}

@if(ModuleExists("ModSettingsModule"))
func ModOriginsSettings_Register(settings: ref<ModOriginsSettings>) -> Void {
  ModSettings.RegisterListenerToClass(settings);
}

@if(ModuleExists("ModSettingsModule"))
func ModOriginsSettings_Unregister(settings: ref<ModOriginsSettings>) -> Void {
  ModSettings.UnregisterListenerToClass(settings);
}

@if(!ModuleExists("ModSettingsModule"))
func ModOriginsSettings_Register(settings: ref<ModOriginsSettings>) -> Void {}

@if(!ModuleExists("ModSettingsModule"))
func ModOriginsSettings_Unregister(settings: ref<ModOriginsSettings>) -> Void {}
