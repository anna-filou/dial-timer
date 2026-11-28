// Colours on the settings page that differ from stock Clay.
//
// Clay's main ("primary") buttons, such as Save, are white text on orange,
// which is hard to read. This changes them to black text on a lighter orange.
// The rule covers every primary button, not only Save, so a primary button
// added to config.js later gets the same colours automatically.
//
//   resting: black on #FF7E4D  (stock: white on #FF4700)
//   pressed: black on #FF5F5F  (stock: white on #FF0000)
//
// Clay copies this function into the settings page and runs it there, so it
// must not use anything defined outside itself.

module.exports = function() {
  var style = document.createElement('style');
  // Same selectors as Clay's own rule for primary buttons. Added after
  // Clay's styles, so these colours win.
  style.textContent =
    '.button.primary, .button[type=submit],' +
    ' button.primary, button[type=submit] {' +
    ' background-color: #FF7E4D; color: #000000;' +
    ' -webkit-tap-highlight-color: #FF5F5F; }' +
    '.button.primary:active, .button[type=submit]:active,' +
    ' button.primary:active, button[type=submit]:active {' +
    ' background-color: #FF5F5F; }';
  document.head.appendChild(style);
};
