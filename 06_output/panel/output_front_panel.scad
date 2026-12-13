include <eurorack.scad>

 difference() {
     panel(hp(4));
     
     euroRackMountHoles(0, 1);
     
     jack(10, 23.75);
     jack(10, 33.75);
     
     pot(10, 49.75);
     jack(10, 67.25);
     
     jackThick(10, 86.234);
     jackThick(10, 104.25);
 }