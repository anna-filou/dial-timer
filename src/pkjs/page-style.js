// How the settings page differs from stock Clay. The same in every PET
// Projects app (3 Tasks, Dial Timer, Notes++).
//
// 1. Button colours. Clay's main ("primary") buttons, such as Save, are white
//    text on orange, which is hard to read. This changes them to black text
//    on a lighter orange. The rule covers every primary button, not only
//    Save, so a primary button added to config.js later gets the same
//    colours automatically.
//      resting: black on #FF7E4D  (stock: white on #FF4700)
//      pressed: black on #FF5F5F  (stock: white on #FF0000)
//
// 2. Full-width items. Clay pads every item in a section 0.75rem on each
//    side, and the styles of selects, toggles, inputs, colours and sliders
//    take that padding away (radio buttons and checkboxes halve it on the
//    right) with rules just as strong, which only win if they come later in
//    the page. In the Pebble app on the phone they can come first, and those
//    items are then inset twice. The same happens to the button colours.
//
// Every rule here is stronger than Clay's (the form's id, or one class
// more), so it wins wherever it ends up in the page.
//
// Clay copies this function into the settings page and runs it there, so it
// must not use anything defined outside itself.

module.exports = function() {
  var style = document.createElement('style');
  style.textContent =
    // 1. Button colours: Clay's own selectors for primary buttons, inside
    // the form.
    '#main-form .button.primary, #main-form .button[type=submit],' +
    ' #main-form button.primary, #main-form button[type=submit] {' +
    ' background-color: #FF7E4D; color: #000000;' +
    ' -webkit-tap-highlight-color: #FF5F5F; }' +
    '#main-form .button.primary:active, #main-form .button[type=submit]:active,' +
    ' #main-form button.primary:active, #main-form button[type=submit]:active {' +
    ' background-color: #FF5F5F; }' +
    // 2. Full-width items.
    '.section > .component.component-select,' +
    ' .section > .component.component-toggle,' +
    ' .section > .component.component-input,' +
    ' .section > .component.component-color,' +
    ' .section > .component.component-slider { padding: 0; }' +
    '.section > .component.component-radio,' +
    ' .section > .component.component-checkbox { padding-right: 0.375rem; }';
  document.head.appendChild(style);
};
