// One cue per beat. N = eye level, G = hands or raised object, D = floor or
// low hands, F = facing passerby, L C R P = scanning the horizon. The head leads the reach. A fixed gaze does not reverse with the
// arm cycle. Each entry uses the corresponding row in harbor-cast.mjs.
const cues={
 seamen:[
  'DDGGNNGG', // Crate from deck to waist
  'NGGDDDDG', // Line moving down through the hands
  'GDDDGDDG', // Follow the mop across the deck
  'LLCRPPRC', // Raise the telescope
  'GGDDGNNG', // Lift a coil over the arm
  'NGGDDGGG'  // Enter the tally
 ],
 seawomen:[
  'NGDDDDGG', // Roll canvas
  'GDDGGNGG', // Check the coil
  'NGGGDDDG'  // Pull the rigging
 ],
 men:[
  'GGDDDDGG', // Ledger
  'GGDGNNNG', // Candle bundle
  'GDDGGDDG', // Winding cord
  'GDDDDGGG', // Hammer down, check the hoop
  'GGDDDDGG', // Printer
  'NFNNGGNN', // Reins
  'GGGGNFNG', // Polishing a cup
  'GNNFFNNG', // Offer the fish
  'NNFFNNNG', // Hand over parcel
  'NGGGGNNF', // Trace lines in book
  'GGGNNFGG', // Reel
  'GDDDDDDG', // Hammer
  'NFGGGGNN', // Letter
  'GDDGGGDD', // Cloth swatch
  'GNNFFNNG', // Offer bread
  'GGDDGGNG', // Check the fish
  'NGDDGGGG', // Compare time
  'RPPRCLLC', // Scan the horizon
  'GGDDDDGG', // Check purse
  'GDDGGNGG'  // Mix tonic
 ],
 women:[
  'GDDDDGDG', // Stitch
  'GNNFFNNG', // Offer a fish
  'GGGNNFGG', // Check pewter
  'NNGGGGNN', // Read the page
  'GGNNNNGG', // Raise vial to eye
  'FNNNFFNN', // Fan
  'GNNFFNNG', // Deliver letter
  'GDDDGDDG', // Count coins
  'GGNNNNGG', // Offer apple
  'GGDDDDGG', // Hymnal
  'GGGGNFNG', // Examine ribbon
  'GGDDDDGG', // Wrap candles
  'NGGGDDDG', // Stow letter
  'NNFFNNNG', // Offer bread
  'GDGGDDDG', // Cut yarn
  'GDDGGGDD', // Inspect fish
  'GGNNFGGG', // Letter
  'GDDDDGGG', // Inspect hammer strike
  'NNFFNNNN', // Reins
  'GDDGDDGG'  // Count change
 ]
}
export const gesture=[0,1,2,3,3,2,1,0]
export function workPose(type,index,beat){
 const key=cues[type][index][beat]
 return {key}
}
