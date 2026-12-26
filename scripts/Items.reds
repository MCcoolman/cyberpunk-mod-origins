// Adds the origin as the last line of item tooltips

@addField(AGenericTooltipController)
private let m_modOriginText: wref<inkText>;

@addMethod(AGenericTooltipController)
protected final func ShowModOrigin(data: ref<ATooltipData>, container: wref<inkCompoundWidget>, left: Float, top: Float) -> Void {
  let text: String = ModOriginItems.Describe(data);
  let widget: ref<inkText>;

  if !IsDefined(this.m_modOriginText) {
    if Equals(text, "") || !IsDefined(container) {
      return;
    }
    widget = ModOriginWidget.Create(container, 32, n"MainColors.Bumped_Tooltip_CommonXSmall");
    widget.SetWrapping(true, 650.0, textWrappingPolicy.PerCharacter);
    widget.SetMargin(left, top, 0.0, 20.0);
    this.m_modOriginText = widget;
  }
  ModOriginWidget.SetText(this.m_modOriginText, text);
}

public abstract class ModOriginItems {

  public final static func Describe(data: ref<ATooltipData>) -> String {
    let settings: ref<ModOriginsSettings> = ModOriginsSettings.Get();
    let id: TweakDBID = ModOriginItems.GetRecord(data);
    if !IsDefined(settings) || !settings.showItems || !TDBID.IsValid(id) || !ModOrigins.IsReady() {
      return "";
    }
    return ModOriginText.Describe(ModOrigins.Find(id), settings, "\n", 3);
  }

  // The tooltips get their item in one of three forms
  private final static func GetRecord(data: ref<ATooltipData>) -> TweakDBID {
    let wrapper: ref<UIInventoryItemTooltipWrapper> = data as UIInventoryItemTooltipWrapper;
    if IsDefined(wrapper) {
      return IsDefined(wrapper.m_data) ? wrapper.m_data.GetRealTweakDBID() : t"";
    }

    let inventory: ref<InventoryTooltipData> = data as InventoryTooltipData;
    if IsDefined(inventory) {
      return ItemID.GetTDBID(inventory.itemID);
    }

    let minimal: ref<MinimalItemTooltipData> = data as MinimalItemTooltipData;
    if IsDefined(minimal) {
      return ItemID.IsValid(minimal.itemID) ? ItemID.GetTDBID(minimal.itemID) : minimal.itemTweakID;
    }
    return t"";
  }
}

// Clothing, cyberware, consumables, recipes, mods
@wrapMethod(ItemTooltipCommonController)
public func SetData(tooltipData: ref<ATooltipData>) -> Void {
  wrappedMethod(tooltipData);
  this.ShowModOrigin(tooltipData, inkWidgetRef.Get(this.m_categoriesWrapper) as inkCompoundWidget, 20.0, 4.0);
}

// Weapons
@wrapMethod(NewItemTooltipCommonController)
public func SetData(tooltipData: ref<ATooltipData>) -> Void {
  wrappedMethod(tooltipData);
  let bottom: wref<inkWidget> = inkWidgetRef.Get(this.m_itemBottomContainer);
  this.ShowModOrigin(tooltipData, bottom.GetParentWidget() as inkCompoundWidget, 0.0, 0.0);
}

// Cyberdecks
@wrapMethod(CyberdeckTooltip)
public func SetData(tooltipData: ref<ATooltipData>) -> Void {
  wrappedMethod(tooltipData);
  this.ShowModOrigin(tooltipData, inkWidgetRef.Get(this.m_categoriesWrapper) as inkCompoundWidget, 0.0, 0.0);
}

// Quickhacks
@wrapMethod(ProgramTooltipController)
public func SetData(tooltipData: ref<ATooltipData>) -> Void {
  wrappedMethod(tooltipData);
  let description: wref<inkWidget> = inkWidgetRef.Get(this.m_descriptionWrapper);
  this.ShowModOrigin(tooltipData, description.GetParentWidget() as inkCompoundWidget, 5.0, -10.0);
}
