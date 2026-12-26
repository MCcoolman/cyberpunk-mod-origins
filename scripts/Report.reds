// Writes red4ext/plugins/ModOrigins/report.txt after loading a save.
// At this point CET and script mods have created their records too.
@wrapMethod(PlayerPuppet)
protected cb func OnMakePlayerVisibleAfterSpawn(evt: ref<EndGracePeriodAfterSpawn>) -> Bool {
  ModOrigins.WriteReport();
  return wrappedMethod(evt);
}
