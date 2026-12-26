// Shows the origin of the selected vehicle in the "call vehicle" window

@addField(VehiclesManagerPopupGameController)
private let m_modOriginText: wref<inkText>;

@wrapMethod(VehiclesManagerPopupGameController)
protected func Select(previous: ref<inkVirtualCompoundItemController>, next: ref<inkVirtualCompoundItemController>) -> Void {
  wrappedMethod(previous, next);
  this.ShowModOrigin(next as VehiclesManagerListItemController);
}

@addMethod(VehiclesManagerPopupGameController)
private final func ShowModOrigin(vehicle: ref<VehiclesManagerListItemController>) -> Void {
  let settings: ref<ModOriginsSettings> = ModOriginsSettings.Get();
  let data: ref<VehicleListItemData> = IsDefined(vehicle) ? vehicle.GetVehicleData() : null;
  let text: String = "";
  let widget: ref<inkText>;
  let window: wref<inkCompoundWidget>;

  if IsDefined(settings) && settings.showVehicles && IsDefined(data) && ModOrigins.IsReady() {
    text = ModOriginText.Describe(ModOrigins.Find(data.m_data.recordID), settings, "  |  ", 2);
  }

  if !IsDefined(this.m_modOriginText) {
    window = this.GetRootCompoundWidget().GetWidgetByPathName(n"containerRoot") as inkCompoundWidget;
    if Equals(text, "") || !IsDefined(window) {
      return;
    }
    // Free strip between the vehicle list and the line above the key hints
    widget = ModOriginWidget.Create(window, 32, n"MainColors.ReadableXSmall");
    widget.SetAnchor(inkEAnchor.BottomLeft);
    widget.SetAnchorPoint(0.0, 1.0);
    widget.SetMargin(80.0, 0.0, 0.0, 98.0);
    this.m_modOriginText = widget;
  }
  ModOriginWidget.SetText(this.m_modOriginText, text);
}
