class CreateSessions < ActiveRecord::Migration[8.1]
  def change
    create_table :sessions do |t|
      t.string :uid
      t.integer :step
      t.boolean :completed

      t.timestamps
    end
  end
end
