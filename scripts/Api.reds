// Where does a record come from?
//   let info = ModOrigins.Find(ItemID.GetTDBID(itemID));

enum ModOriginStatus {
  Unknown = 0,  // Added by a mod, but we can't tell which one
  Vanilla = 1,  // Part of the base game
  Certain = 2,  // Defined in a tweak file of the mod
  Probable = 3, // Found in the scripts of the mod
}

public native struct ModOriginInfo {
  public native let status: ModOriginStatus;
  public native let modName: String;
  public native let nexusId: Uint32;
  public native let changedBy: array<String>;

  // Set if this is only a copy of another item, for example from a store mod.
  // The fields above then describe the original, and this is the mod that made the copy.
  public native let copiedBy: String;
  public native let copiedById: Uint32;
}

public abstract native class ModOrigins {
  public static native func IsReady() -> Bool
  public static native func Find(id: TweakDBID) -> ModOriginInfo
  public static native func WriteReport() -> Bool
  public static native func Version() -> String
}
