
counter = 0;
let all_grid = 0;
let all_bat  = 0;
let in_grid = 1;
let in_bat_discharge  = 0;
let in_pv   = 1;
let bat_soc = 0;

let out_house       = 1;
let out_bat_charge  = 0;
let out_wallbox     = 0;
let out_wallbox2    = 0;
let out_heatpump    = 0;
let out_grid_selling = 0;

let out_wallbox_status  = "A1";
let out_wallbox2_status = "A1"; 

let  in_data = Array(3);
let  out_data = Array(6);

const centerplugin_in = 
      {
         id: 'centerplugin_in',
         beforeDatasetsDraw: function (chart) 
         {  
          let { ctx, chartArea: { left, top, width, height } } = chart;  
          // Calculate center coordinates  
          centerX = left + width / 2;  
          centerY = top + height / 2;  

          ctx.save(); // Save current context state  
          ctx.font = 'bold 1.2em Arial'; // Font size and family    
          ctx.textAlign    = 'center'; // Center-align text  
          ctx.textBaseline = 'middle'; // Vertically center text 
          ctx.fillStyle    = 'rgba(255, 99, 132, 1)';
          ctx.fillText('Netz: '+ in_grid, centerX, centerY + -20); // Line 2 (e. 
          ctx.fillStyle    =   'rgba(54, 162, 235, 1)';
          ctx.fillText('Bat: '+  in_bat_discharge, centerX, centerY ); // Line 2 (e.g., total value)  
          ctx.fillStyle    =   'rgba(255, 205, 86, 1)';
          ctx.fillText('PV: '+ in_pv, centerX, centerY +20); // Line 2 (e.g., total value)  
          
          ctx.restore(); // Restore context state 
         }
};

const centerplugin_out = 
      {
         id: 'centerplugin_out',
         beforeDatasetsDraw: function (chart) 
         {  
          let { ctx, chartArea: { left, top, width, height } } = chart;  
          // Calculate center coordinates  
          centerX = left + width / 2;  
          centerY = top + height / 2;  
          ctx.save(); // Save current context state  
          ctx.font = 'bold 1.2em Arial'; // Font size and family    
          ctx.textAlign    = 'center'; // Center-align text  
          ctx.textBaseline = 'middle'; // Vertically center text 
          ctx.fillStyle    =  'rgba(0, 255, 132, 1)';  // green grid selling
          ctx.fillText('Netz: '+ out_grid_selling, centerX, centerY + -40); // Line 2 (e. 
          ctx.fillStyle    =   'rgba(54, 162, 235, 1)';
          ctx.fillText('Bat: '+  out_bat_charge, centerX, centerY -20); // Line 2 (e.g., total value)  
          ctx.fillStyle    =    'rgba(255, 100, 0, 1)';
          ctx.fillText('WP: '+  out_heatpump, centerX, centerY ); // Line 2 (e.g., total value)  
          ctx.fillStyle    =   'rgba(100, 255, 255,1)';
          ctx.fillText('WB1: '+  out_wallbox, centerX, centerY +20); // Line 2 (e.g., total value) 
          ctx.fillStyle    =   'rgba(244, 248, 248,1)';   
          ctx.fillText('WB2: '+  out_wallbox2, centerX, centerY +40); // Line 2 (e.g., total value)           
          ctx.fillStyle    =   'rgba(255, 255, 150, 1)';
          ctx.fillText('Haus: '+ out_house, centerX, centerY +60); // Line 2 (e.g., total value)  
          
          ctx.restore(); // Restore context state 
         }
};

let frm1 = document.getElementById('gridleft');
let ctx1 = document.getElementById('myChart1');
ctx1.width = frm1.clientWidth -10;

let frm2 = document.getElementById('gridright');
let ctx2 = document.getElementById('myChart2');
ctx2.width = frm2.clientWidth - 10;

let myChart1 = new Chart(
  ctx1,
  {
     data: {
       datasets: [{
                    data: [40,35, 25],
                    // Data points for each segment
                    backgroundColor: [
                        'rgba(255, 99, 132, 1)', //grid
                        'rgba(54, 162, 235, 1)', //bat
                        'rgba(255, 205, 86, 1)', //pv
                     ],
                    borderWidth: 0 // Border width for each segment
                }]
     },
     type: 'doughnut', 
     plugins: [centerplugin_in],
    
     options: {
      cutout: '82%',
      responsive: true, 
      animation: false,
     }   

  }
);

let myChart2 = new Chart(
  ctx2,
  {
    data: {
         datasets: [{
                    data: [1,2,3,4,5,6],
                    // Data points for each segment
                    backgroundColor: [
                        'rgba(0, 255, 132, 1)',  // green grid selling
                        'rgba(54, 162, 235, 1)', // blue bat charge
                        'rgba(255, 100, 20, 1)',  // red heatpump
                        'rgba(100, 255, 255, 1)', // gray wallbox
                        'rgba(255, 255, 150, 1)',  // light yellow
                        'rgba(221, 224, 206, 1)',  // light gray
                     ],
                    borderWidth: 0 // Border width for each segment
                }]
    },

    type: 'doughnut',
    plugins: [centerplugin_out],
   
    options: {
       cutout: '82%',
       responsive: true, 
       animation: false,
    }
  }

);


function updateButtonClass(wbid, variablenWert) {
    const myimg = document.getElementById(wbid);
    
    // Alle Klassen entfernen
    myimg.classList.remove("filter-off", "filter-green", "filter-greenblue", "filter-blue", "filter-red");
    variablenWert = variablenWert.substring(variablenWert.length-2, variablenWert.length-1)
    // Mapping-Objekt definieren (Wert -> CSS-Klasse)
    const klassenMap = {
        "default": "filter-off",
        "A": "filter-green",
        "B": "filter-greenblue",
        "C": "filter-blue",
        "o": "filter-red"
    };

    // Klasse dynamisch auslesen (mit Fallback auf default)
    const neueKlasse = klassenMap[variablenWert] || "filter-off";
    myimg.classList.add(neueKlasse);
}


 function reqListener () 
 {
      myResponse = this.responseText;
      myArray = myResponse.split(",");

      // test              grid-w   -in        -out       timeout  soc    bat    pv_w     pv-day  pv-total  hpump   wallbox1  wallbox2 
      //myArray = ["12:00","3101",  "3333.00", "2222.00",  "0",   "50",  "333",  "500",  "1000", "6000",   "888",  "2500",    "1200","0","0"];
      //            0       1        2          3           4      5      6       7       8       9         10      11
      counter++;
      //console.log(myArray);
     
      if (myArray[1] != null)
      { 
        all_grid = parseInt(myArray[1]);
        if (all_grid >0){ in_grid= all_grid;} else {in_grid = 0;}
        if (all_grid <0){ out_grid_selling = -all_grid} else {out_grid_selling = 0;}

      
        all_bat = parseInt(myArray[6]);
        if (all_bat > 0) {in_bat_discharge = all_bat;} else {in_bat_discharge = 0;}
        if (all_bat < 0) {out_bat_charge   = all_bat;} else {out_bat_charge = 0;}
        
        in_pv = parseInt(myArray[7]);  
        out_heatpump = parseInt(myArray[10]);
        out_wallbox  = parseInt(myArray[11]);
        out_wallbox2 = parseInt(myArray[12]);
        out_wallbox_status  = myArray[13];
        out_wallbox2_status = myArray[14];
 
        // neu
        updateButtonClass("imgwb1", out_wallbox_status);
        updateButtonClass("imgwb2", out_wallbox2_status); 
       

        //out_wallbox   = Math.floor(Math.random() * 5) + counter;
       
        //if ((in_grid + in_bat_discharge + in_pv) < (out_heatpump + out_wallbox))
        //{
        //   out_house = 0;
        //}
        //else
        //{ 
          out_house = (all_grid + in_bat_discharge + out_bat_charge + in_pv) - (out_heatpump + out_wallbox + out_wallbox2)
        //}
        bat_soc = parseInt(myArray[5]);
      }
      else
      {
        
        //* test simulation
        updateButtonClass("imgwb1", "B1");
        updateButtonClass("imgwb2", "A1");
        
        
        all_grid          = Math.floor(Math.random() * 10) + counter;
        all_bat           = 10
        in_grid           = Math.floor(Math.random() * 10) + counter;
        in_bat_discharge  = Math.floor(Math.random() * 5) + counter;
        in_pv             = Math.floor(Math.random() * 5) + counter;
        out_grid_selling  = 0;
        out_heatpump      = 200;
        out_wallbox       = 1000;
        out_wallbox2      = 1100;
        bat_soc           = 12;
        out_house         = all_grid - 1;
        
        //*/
      }
 
  in_data[0] =in_grid;
  in_data[1] =in_bat_discharge;
  in_data[2] =in_pv;
  myChart1.data.datasets[0].data = in_data;
  myChart1.update();

  out_data[0] = out_grid_selling
  out_data[1] = out_bat_charge;
  out_data[2] = out_heatpump;
  out_data[3] = out_wallbox;
  out_data[4] = out_house;
  out_data[5] = out_wallbox2;
  myChart2.data.datasets[0].data = out_data;
  myChart2.update();

  document.getElementById('GRID_WATT').innerHTML = all_grid;
  document.getElementById('PV_WATT').innerHTML   = in_pv;
  document.getElementById('BAT_SOC').innerHTML   = bat_soc;
  document.getElementById('BAT_WATT').innerHTML  = all_bat;

};


var oReq = new XMLHttpRequest();
oReq.addEventListener("load", reqListener);

setInterval(function() {
  oReq.open("GET", "/fetch");
  oReq.send();
  actTime = new Date();
}, 1000);         

