// The phone side of Dial Timer.
//
// Its only job is the settings page: Clay (Pebble's official settings kit)
// shows the page described in config.js when the gear icon is tapped, and
// sends the choices to the watch when Save is pressed. pageStyle sets the
// button colours and keeps items full width (see page-style.js).

var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var pageStyle = require('./page-style');

new Clay(clayConfig, pageStyle);
