import "frida-il2cpp-bridge";

Il2Cpp.perform(() => {
  Il2Cpp.$config.unityVersion = "2022.3.62f1";

  const game = Il2Cpp.domain.assembly("WhackClient").image;
  const GameController = game.class("WhackClient.GameController");
  const tapped = new Set();

  GameController.method("Update").implementation = function () {
    const ret = this.method("Update").invoke();

    const now = this.method("CurrentTimeMs").invoke();
    const schedule = this.field("_schedule").value;  // List<MoleSpawn>
    const count = schedule.method("get_Count").invoke(); // generic list methods
    const getItem = schedule.method("get_Item"); // generic list methods

    for (let i = 0; i < count; i++) {
      const mole = getItem.invoke(i); // MoleSpawn
      const index = mole.field("Index").value;
      if (tapped.has(index)) continue; // mole is already tapped

      const spawn = mole.field("SpawnMs").value;
      const cell = mole.field("Cell").value;

      // Tap as soon as the mole is up; one tap per mole.
      if (now >= spawn) {
          this.method("RegisterTap").invoke(cell);
          tapped.add(index);
      }
    }

    return ret;
  }
});
