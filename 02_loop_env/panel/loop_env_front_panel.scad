include <eurorack.scad>

 difference() {
     panel(hp(6));
     
     euroRackMountHoles(0, 0);
     euroRackMountHoles(3, 3); 
       
     jack(8.25, 20.25);
     pushButton(21.25, 20.25);
     
     switch(8.25, 34.25);
     pot(21.25, 33);
     
     pot(8.25, 54.31);
     jack(21.25, 54.25);
     
     pot(8.25, 70.25);
     jack(21.25, 70.25);
     
     pot(8.25, 90.25);
     switch(21.25, 90.25);
     
     jack(6.25, 105.25);
     led(13.21 + 1.27, 102.75);
     led(13.21 + 1.27, 110.22);
     jack(23.25, 105.25);
       
 }