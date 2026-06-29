'use strict';

const NAMESPACE = 'CampOData';
const CONTAINER = 'Schedule';

const ACTIVITY_PROPS = new Set(['id', 'day', 'time', 'name', 'location', 'capacity', 'isCancelled']);
const REMARK_PROPS = new Set(['id', 'activityId', 'author', 'content', 'isInternal']);

const METADATA_XML = `<?xml version="1.0" encoding="UTF-8"?>
<edmx:Edmx xmlns:edmx="http://docs.oasis-open.org/odata/ns/edmx" Version="4.0">
  <edmx:DataServices>
    <Schema xmlns="http://docs.oasis-open.org/odata/ns/edm" Namespace="${NAMESPACE}">
      <EntityType Name="Activity">
        <Key>
          <PropertyRef Name="id"/>
        </Key>
        <Property Name="id" Type="Edm.Int32" Nullable="false"/>
        <Property Name="day" Type="Edm.String"/>
        <Property Name="time" Type="Edm.String"/>
        <Property Name="name" Type="Edm.String"/>
        <Property Name="location" Type="Edm.String"/>
        <Property Name="capacity" Type="Edm.Int32"/>
        <Property Name="isCancelled" Type="Edm.Boolean"/>
        <NavigationProperty Name="RelatedRemarks" Type="Collection(${NAMESPACE}.Remark)"/>
      </EntityType>
      <EntityType Name="Remark">
        <Key>
          <PropertyRef Name="id"/>
        </Key>
        <Property Name="id" Type="Edm.Int32" Nullable="false"/>
        <Property Name="activityId" Type="Edm.Int32"/>
        <Property Name="author" Type="Edm.String"/>
        <Property Name="content" Type="Edm.String"/>
        <Property Name="isInternal" Type="Edm.Boolean"/>
      </EntityType>
      <EntityContainer Name="${CONTAINER}">
        <EntitySet Name="Activities" EntityType="${NAMESPACE}.Activity">
          <NavigationPropertyBinding Path="RelatedRemarks" Target="Remarks"/>
        </EntitySet>
        <EntitySet Name="Remarks" EntityType="${NAMESPACE}.Remark"/>
      </EntityContainer>
    </Schema>
  </edmx:DataServices>
</edmx:Edmx>`;

module.exports = {
  NAMESPACE,
  CONTAINER,
  ACTIVITY_PROPS,
  REMARK_PROPS,
  METADATA_XML,
};
