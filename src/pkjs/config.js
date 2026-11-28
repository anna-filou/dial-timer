// The settings page, described for Clay (Pebble's official settings kit).
//
// Clay turns this list into the page you see in the Pebble phone app. Every
// piece here is a stock Clay piece. Each "messageKey" is the name under which
// the choice is sent to the watch; the same names are listed in package.json.

module.exports = [
  {
    type: 'heading',
    defaultValue: 'Visual Timer'
  },
  {
    type: 'section',
    items: [
      {
        type: 'radiogroup',
        messageKey: 'NUMBERS_INSIDE',
        label: 'Dial numbers',
        // Sent to the watch as the number 0 or 1.
        serializeValueAs: 'integer',
        defaultValue: '0',
        options: [
          { label: 'Outside the dial', value: '0' },
          { label: 'Inside the dial', value: '1' }
        ]
      },
      {
        type: 'color',
        messageKey: 'WEDGE_COLOR',
        label: 'Colour',
        defaultValue: 'FF0000',
        // Not all 64 Pebble colours: only the 21 that stand out from the
        // white dial and still show the black tick marks (at least 3:1
        // contrast against both, as the watch displays them).
        layout: [
          ['FF0000', 'FF0055', 'FF00AA', 'FF5500', 'AA5555', 'AA5500', 'AA0055'],
          ['55AA00', '00AA00', '55AA55', '00AA55', '0055AA', '0055FF', '0000FF'],
          ['5555FF', '5555AA', '5500FF', 'AA55FF', 'AA00FF', 'AA55AA', 'AA00AA']
        ]
      }
    ]
  },
  {
    type: 'submit',
    defaultValue: 'Save'
  }
];
