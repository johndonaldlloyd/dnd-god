const Tide = {
  version:1, title:'The Last Crossing',
  law:'At moonrise the sea turns to glass. Only the ferry can break it until spring.',
  scenes:[
    {title:'A light on the pier',text:'The ferry is one rope away from leaving. A girl holds up a tin lamp. Across the channel, her brother answers with two short flashes.\n\n“Please,” she says. “He can’t swim.” The captain has room for one more. The tide is already slowing.',
    options:[
      {label:'Give her your fare. Ask the crew to collect her brother.',to:1,gain:'A seat for the girl'},
      {label:'Signal her brother to launch the skiff before the ice closes in.',dc:13,to:2,fail:3,gain:'A borrowed skiff'},
      {label:'Ask the captain why the lamp has his initials.',to:4,gain:'Family signal'}
    ]},
    {title:'The empty pier',text:'She climbs aboard. The captain counts both children on his list. The captain passes you his coat. There’s bread in one pocket and a warm iron key in the other. “We’ll get them both home,” he says. “Boathouse. Make yourself useful.”',
    options:[{label:'Open the boathouse.',to:5,gain:'Shelter'}]},
    {title:'Two oars',text:'The skiff scrapes against the pier. Her brother hands you the oars and takes his sister’s cold hands between his. There is still time to reach the ferry.',
    options:[{label:'Row them out to the ferry.',to:6},{label:'Pull the skiff ashore and find shelter together.',to:5}]},
    {title:'A sound like a spoon on china',text:'The skiff stops halfway across. Her brother steps gingerly onto the new glass. He is dry and very much alone. The captain lowers a coil of rope.',
    options:[{label:'Have the ferry crew pull him in. Stay on the pier.',to:1,gain:'A seat for the girl'},{label:'Guide him to shore with the rope. Take both children inside.',to:5,gain:'A line across the glass'}]},
    {title:'Three short flashes',text:'“My children,” he says. “They think I sold the house for this boat.” He turns his ring around his finger. “I did.”\n\nHe waves her brother over to the sheltered dock behind the boathouse. The girl offers you the lamp.',
    options:[{label:'Let her decide who to signal.',to:5,gain:'An invitation home'},{label:'Offer your place and let them talk on the way.',to:1,gain:'A seat for the girl'}]},
    {title:'The winter house',text:'Smoke curls out of the old boathouse chimney. Inside, the night crew make room at the table. Someone has left a plate by the window.',
    options:[{label:'Set the lamp in the window for their father.',need:'An invitation home',to:7},{label:'Ask the siblings to trade their skiff for passage upriver.',need:'A borrowed skiff',to:8},{label:'Sit down while the soup is hot.',to:9}]},
    {title:'The other shore',text:'Both children board. By dawn the skiff sits high and dry on the ferry deck. Under its seat you find a map with three islands drawn in a child’s hand. A fourth is penciled in beside your name.',options:[]},
    {title:'A place at the table',text:'Three flashes. Then the ferry turns around. The captain comes in carrying the deed to the boat. His daughter slides him the plate by the window. “Soup first,” she says.',options:[]},
    {title:'Northbound',text:'The river pilot inks three names into her book. Behind you, the last ripple in the sea hardens into a little ridge of blue.',options:[]},
    {title:'Enough for tonight',text:'The crew teach you to play stones. By the time the moon clears the roof you’ve won two buttons and a job for the winter.',options:[]}
  ]
}
if (typeof module !== 'undefined') module.exports = Tide
