export const ANCESTOR_TABLE = {
  card: {backgroundColor: "#ffffff", _rank: 1},
  ".dark .card": {
    backgroundColor: "#000000",
    _rank: 2,
    _target: "card",
    _when: {up: [{classes: ["dark"]}]},
  },
  label: {color: "#111111", _rank: 1},
  ".group:hover .label": {
    color: "#eeeeee",
    _rank: 2,
    _target: "label",
    _when: {up: [{classes: ["group"], state: "hover"}]},
  },
  ".p > .c": {width: 5, _target: "c", _when: {up: [{classes: ["p"], child: true}]}},
  x: {height: 1, _rank: 1},
  ".x.y": {height: 2, _rank: 2, _target: "x", _when: {self: ["y"]}},
  "btn:hover": {opacity: 0.5},
  ".p .link:hover": {
    opacity: 0.25,
    _target: "link:hover",
    _when: {up: [{classes: ["p"]}]},
  },
};
