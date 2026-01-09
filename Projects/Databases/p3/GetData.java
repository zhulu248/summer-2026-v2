import java.io.FileWriter;
import java.io.IOException;
import java.sql.Connection;
import java.sql.ResultSet;
import java.sql.SQLException;
import java.sql.Statement;
import java.util.TreeSet;
import java.util.Vector;

//Added
import java.util.HashMap;
import java.util.Map;

import org.json.JSONObject;
import org.json.JSONArray;

public class GetData {

    static String prefix = "project3.";

    // You must use the following variable as the JDBC connection
    Connection oracleConnection = null;

    // You must refer to the following variables for the corresponding 
    // tables in your database
    String userTableName = null;
    String friendsTableName = null;
    String cityTableName = null;
    String currentCityTableName = null;
    String hometownCityTableName = null;

    // DO NOT modify this constructor
    public GetData(String u, Connection c) {
        super();
        String dataType = u;
        oracleConnection = c;
        userTableName = prefix + dataType + "_USERS";
        friendsTableName = prefix + dataType + "_FRIENDS";
        cityTableName = prefix + dataType + "_CITIES";
        currentCityTableName = prefix + dataType + "_USER_CURRENT_CITIES";
        hometownCityTableName = prefix + dataType + "_USER_HOMETOWN_CITIES";
    }

    // TODO: Implement this function
    @SuppressWarnings("unchecked")
    public JSONArray toJSON() throws SQLException {

        // This is the data structure to store all users' information
        JSONArray users_info = new JSONArray();
        
        try (Statement stmt = oracleConnection.createStatement(ResultSet.TYPE_SCROLL_INSENSITIVE, ResultSet.CONCUR_READ_ONLY)) {
            // Your implementation goes here....

            // Base users: create each user object 
            // Handles the default values
            ResultSet rst = stmt.executeQuery(
                "SELECT DISTINCT first_name, last_name, gender, user_id, "
              + "       year_of_birth AS YOB, month_of_birth AS MOB, day_of_birth AS DOB "
              + "FROM " + userTableName
            );

            while (rst.next()) {
                JSONObject user = new JSONObject()
                    .put("MOB",        rst.getInt("MOB"))
                    .put("hometown",   new JSONObject())     
                    .put("current",    new JSONObject())     
                    .put("gender",     rst.getString("gender"))
                    .put("user_id",    rst.getInt("user_id"))
                    .put("DOB",        rst.getInt("DOB"))
                    .put("last_name",  rst.getString("last_name"))
                    .put("first_name", rst.getString("first_name"))
                    .put("YOB",        rst.getInt("YOB"))
                    .put("friends",    new JSONArray());     

                users_info.put(user);
            }

            rst.close();

            // Use to get the user's hometown and current city
            Map<Integer, JSONObject> user_to_hometown = new HashMap<>();
            Map<Integer, JSONObject> user_to_current  = new HashMap<>();

            ResultSet rst2 = stmt.executeQuery(
                "SELECT DISTINCT h.user_id, c.country_name, c.city_name, c.state_name "
              + "FROM " + hometownCityTableName + " h "
              + "JOIN " + cityTableName + " c ON h.hometown_city_id = c.city_id"
            );

            while (rst2.next()) {
                JSONObject hometown = new JSONObject()
                    .put("country", rst2.getString("country_name"))
                    .put("city",    rst2.getString("city_name"))
                    .put("state",   rst2.getString("state_name"));
                user_to_hometown.put(rst2.getInt("user_id"), hometown);
            }
            rst2.close();

            ResultSet rst3 = stmt.executeQuery(
                "SELECT DISTINCT u.user_id, c.country_name, c.city_name, c.state_name "
              + "FROM " + currentCityTableName + " u "
              + "JOIN " + cityTableName + " c ON u.current_city_id = c.city_id"
            );

            while (rst3.next()) {
                JSONObject current = new JSONObject()
                    .put("country", rst3.getString("country_name"))
                    .put("city",    rst3.getString("city_name"))
                    .put("state",   rst3.getString("state_name"));
                user_to_current.put(rst3.getInt("user_id"), current);
            }
            rst3.close();

            // Create a map from the user to the friend list
            Map<Integer, JSONArray> user_to_friend = new HashMap<>();

            ResultSet rst4 = stmt.executeQuery(
                "SELECT DISTINCT f.user1_id, f.user2_id "
              + "FROM " + friendsTableName + " f "
              + "WHERE f.user1_id < f.user2_id"
            );

            while (rst4.next()) {
                int u1 = rst4.getInt("user1_id");
                int u2 = rst4.getInt("user2_id");

                JSONArray friend_list = user_to_friend.get(u1);
                if (friend_list == null) {
                    friend_list = new JSONArray();
                    user_to_friend.put(u1, friend_list);
                }
                
                friend_list.put(u2);
            }
            rst4.close();

            // Adds the hometowns, currents, and friend lists if they exist
            for (int i = 0; i < users_info.length(); i++) {
                JSONObject user = users_info.getJSONObject(i);
                int key = user.getInt("user_id");

                JSONObject hometown = user_to_hometown.get(key);
                if (hometown != null) {
                    user.put("hometown", hometown);
                }

                JSONObject current = user_to_current.get(key);
                if (current != null) {
                    user.put("current", current);
                }

                JSONArray friends = user_to_friend.get(key);
                if (friends != null) {
                    user.put("friends", friends);
                }
            }






            
            
            stmt.close();
        } catch (SQLException e) {
            System.err.println(e.getMessage());
        }

        return users_info;
    }

    // This outputs to a file "output.json"
    // DO NOT MODIFY this function
    public void writeJSON(JSONArray users_info) {
        try {
            FileWriter file = new FileWriter(System.getProperty("user.dir") + "/output.json");
            file.write(users_info.toString());
            file.flush();
            file.close();

        } catch (IOException e) {
            e.printStackTrace();
        }

    }
}
