Java.perform(function () {
  let FP = 256.0 // extracted from GameView.java
  let TREX_POS = 100+44; // extracted from GameView.java
  let JUMP_CUTOFF = 112.56; // Trial and error
  let BASE_SPEED = 3000.0; // extracted at runtime

  var GameController = Java.use("com.ctf.trex.GameController");
  var NativeBridge = Java.use("com.ctf.trex.NativeBridge");
  
  GameController.shouldJump.implementation = function () {
    var NB = NativeBridge.INSTANCE.value;
    if (NB === null) return false;
    if (!NB.onGround()) return false;

    var nearestX = 99999999;
    for (var i = 0; i < NB.obstacleCount(); i++) {
      var x = NB.obstacleX(i) / FP;
      if (x > TREX_POS && x < nearestX) {
        nearestX = x;
      }
    }

    var speedRatio = NB.speed() / BASE_SPEED;
    if (nearestX-TREX_POS < JUMP_CUTOFF * speedRatio) {
      return true;
    }

    return false;
  }
});
