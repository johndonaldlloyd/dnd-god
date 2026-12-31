// Original rules fixture. Every outcome is authored, including the cost of retreat.
const Beacon = {
  version:1, title:'The Last Bell', law:'Three strokes close the floodgates. The keeper can hear the bell, but cannot see the tower.',
  scenes:[
    {title:'One breath between waves',text:'Two strokes. A ferry full of sleeping passengers drifts toward the open spillway. The bell rope has snapped. A deckhand points to a brass lever under the steps. “I can hold the boat for one more wave.”',
      options:[
        {label:'Climb the wet chain and strike the bell.',dc:14,to:2,fail:3,stakes:'A fall into the spillway is fatal. The gates will stay open.'},
        {label:'Read the worn plate beside the lever.',to:1,gain:'The emergency striker'},
        {label:'Cut the towline and beach the ferry. Sacrifice the cargo.',to:4}
      ]},
    {title:'A single tooth',text:'The plate shows a hammer resting against the bell. One tooth remains on the gear. It will work once.',
      options:[
        {label:'Pull the lever.',need:'The emergency striker',to:2,gain:'Spent the last tooth'},
        {label:'Leave the mechanism intact. Beach the ferry and lose the cargo.',to:4}
      ]},
    {title:'The third stroke',text:'The gates slam shut. The ferry noses into the reeds. The keeper raises a lantern in salute.',
      variants:[{need:'Spent the last tooth',text:'The last tooth shears off. Across the channel, the keeper hears the third stroke and closes the gates. The ferry settles against the quay.'}],
      options:[{label:'Stay to help the next watch.',to:5},{label:'Leave before dawn.',to:6}]},
    {title:'Under the wheel',outcome:'death',text:'The chain tears loose. The current pulls you under the wheel. You die before the third stroke. Downstream, the warning lamps remain dark.',options:[]},
    {title:'On the sandbar',text:'Everyone walks ashore. In the morning the passengers gather scattered letters from the lost mail sacks.',options:[]},
    {title:'The next watch',text:'The relief crew oils the spare striker and hauls a new rope up the tower. By breakfast the bell is ready again.',
      variants:[{need:'Spent the last tooth',text:'The relief crew finds the broken gear. Until the smith returns, you and the deckhand take turns watching the water with a handbell.'}],options:[]},
    {title:'First light',text:'A child on the ferry counts three strokes on the rail with a spoon.',options:[]}
  ]
}
if (typeof module !== 'undefined') module.exports = Beacon
